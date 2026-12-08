#include "App.h"

#include <QApplication>
#include <QDesktopServices>
#include <QRegularExpression>
#include <QSettings>
#include <QSysInfo>
#include <QUrl>
#include <QUuid>
#include "Sistema.h"

namespace {
QSettings config() { return QSettings(QStringLiteral("RichSong"), QStringLiteral("RichSong")); } // HKCU\Software\RichSong\RichSong
const QRegularExpression &keyPattern() { static const QRegularExpression re(QStringLiteral("^[1-9][0-9]{0,9}\\.[a-f0-9]{64}$")); return re; }
}

App::App(const QString &server, bool reset, QObject *parent) : QObject(parent)
{
    qRegisterMetaType<Track>();
    m_api.setServer(server);
    if (reset) config().remove(QStringLiteral("chave"));
    { // ID aleatório desta instalação (só para contar computadores conectados; não identifica ninguém)
        auto c = config();
        QString id = c.value("dispositivo").toString();
        if (!QRegularExpression(QStringLiteral("^[a-f0-9]{32}$")).match(id).hasMatch()) { id = QUuid::createUuid().toString(QUuid::Id128); c.setValue("dispositivo", id); }
        m_api.setDevice(id);
    }
    buildTray();

    // Atualização automática
    m_updater = new Atualizador(server, this);
    connect(m_updater, &Atualizador::status, this, &App::setStatus);
    connect(m_updater, &Atualizador::installing, this, [this](const QString &v) { notify(tr("Atualizando o RichSong para a versão %1…").arg(v)); });

    // A cada 5 min sem enviar música, avisa que este computador continua ligado.
    m_ping.setInterval(5 * 60 * 1000);
    connect(&m_ping, &QTimer::timeout, this, [this] {
        const QString tok = token();
        if (tok.isEmpty() || m_sending || (m_lastSent.isValid() && m_lastSent.secsTo(QDateTime::currentDateTimeUtc()) < 240)) return;
        m_api.ping(tok, [this](int status, const QJsonObject &) { if (status == 401) forgetToken(tr("Desconectado do servidor")); });
    });
    m_ping.start();

    auto *reader = new PlayerReader;
    reader->moveToThread(&m_readerThread);
    connect(&m_readerThread, &QThread::finished, reader, &QObject::deleteLater);
    connect(this, &App::pollPlayer, reader, &PlayerReader::poll);
    connect(reader, &PlayerReader::read, this, &App::onTrack);
    m_readerThread.start();

    m_tick.setInterval(4000);
    connect(&m_tick, &QTimer::timeout, this, [this] { if (!token().isEmpty()) emit pollPlayer(); });
    m_tick.start();

    m_pairPoll.setInterval(3000);
    connect(&m_pairPoll, &QTimer::timeout, this, [this] {
        if (QDateTime::currentDateTimeUtc() > m_pairDeadline) {
            m_pairPoll.stop(); m_pairing = false;
            setStatus(tr("O código expirou. Clique em “Conectar ao servidor”."));
            return;
        }
        m_api.pollPairing(m_code, m_device, [this](int status, const QJsonObject &body) {
            if (!m_pairing || status != 200) return;
            const QString st = body.value("status").toString();
            if (st == "expired") {
                m_pairPoll.stop(); m_pairing = false;
                setStatus(tr("O código expirou. Clique em “Conectar ao servidor”."));
            } else if (st == "ok") {
                const QString key = body.value("token").toString();
                if (!keyPattern().match(key).hasMatch()) return;
                m_pairPoll.stop(); m_pairing = false;
                auto c = config();
                c.setValue("chave", Sistema::protect(key));
                c.setValue("usuario", body.value("username").toString());
                c.setValue("perfil", body.value("profile").toString());
                c.sync();
                Sistema::lockDown(c.fileName());
                m_lastKey.clear();
                m_connect->setText(tr("Conectar outra conta"));
                setStatus(tr("Conectado como @%1 · aguardando o Spotify").arg(body.value("username").toString()));
                notify(tr("Pronto! A música do Spotify deste computador vai aparecer no seu perfil do servidor."));
                emit pollPlayer();
            }
        });
    });

    if (token().isEmpty()) QTimer::singleShot(400, this, &App::pair);
    else {
        setStatus(tr("Conectado como @%1 · abra o Spotify").arg(config().value("usuario").toString()));
        emit pollPlayer();
        QTimer::singleShot(5000, this, [this] { const QString tok = token(); if (!tok.isEmpty() && !m_lastSent.isValid()) m_api.ping(tok, [](int, const QJsonObject &) {}); });
    }
}

App::~App()
{
    m_readerThread.quit();
    m_readerThread.wait(3000);
}

QString App::token() const { return Sistema::unprotect(config().value("chave").toString()); }

void App::buildTray()
{
    m_tray.setIcon(QIcon(QStringLiteral(":/icone.png")));
    m_tray.setToolTip(QStringLiteral("RichSong"));
    m_status = m_menu.addAction(tr("Iniciando…"));
    m_status->setEnabled(false);
    m_menu.addSeparator();
    m_profile = m_menu.addAction(tr("Abrir meu perfil"), this, [this] {
        const QString p = config().value("perfil").toString();
        QDesktopServices::openUrl(QUrl(p.startsWith(m_api.server()) ? p : m_api.server() + "/profile"));
    });
    m_connect = m_menu.addAction(token().isEmpty() ? tr("Conectar ao servidor") : tr("Conectar outra conta"), this, [this] {
        m_pairing = false; m_pairPoll.stop(); pair();
    });
    m_auto = m_menu.addAction(tr("Iniciar com o computador"));
    m_auto->setCheckable(true);
    m_auto->setChecked(Sistema::autostartEnabled());
    connect(m_auto, &QAction::toggled, this, [](bool on) {
        Sistema::setAutostart(on, QApplication::applicationFilePath());
        config().setValue("iniciar", on);
    });
    m_menu.addAction(tr("Procurar atualização"), this, [this] { if (m_updater) { setStatus(tr("Procurando atualização…")); m_updater->checkNow(true); } });
    m_menu.addSeparator();
    m_menu.addAction(tr("Versão %1").arg(QStringLiteral(RICHSONG_VERSION)))->setEnabled(false);
    m_menu.addAction(tr("Sair"), qApp, &QApplication::quit);
    m_tray.setContextMenu(&m_menu);
    connect(&m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger || r == QSystemTrayIcon::DoubleClick) m_tray.showMessage(QStringLiteral("RichSong"), m_status->text(), QSystemTrayIcon::Information, 4000);
    });
    m_tray.show();
}

void App::setStatus(const QString &text)
{
    QString shortText = text.size() > 70 ? text.left(69) + QChar(0x2026) : text;
    m_status->setText(shortText);
    m_tray.setToolTip(QStringLiteral("RichSong\n") + text.left(110));
}

void App::notify(const QString &text)
{
    m_tray.showMessage(QStringLiteral("RichSong"), text, QIcon(QStringLiteral(":/icone-256.png")), 8000);
}

void App::showAlreadyRunning() { notify(tr("O RichSong já está rodando aqui perto do relógio. %1").arg(m_status->text())); }

// Pede um código, abre o servidor no navegador e espera a confirmação.
void App::pair()
{
    if (m_pairing) return;
    m_pairing = true;
    setStatus(tr("Conectando ao servidor…"));
    m_api.startPairing(QSysInfo::machineHostName(), [this](int status, const QJsonObject &body) {
        if (status != 200 || !body.value("ok").toBool()) {
            m_pairing = false;
            setStatus(status == 0 ? tr("Sem conexão com o servidor. Tentando de novo…") : tr("O servidor recusou o pedido. Tente mais tarde."));
            QTimer::singleShot(30000, this, [this] { if (token().isEmpty() && !m_pairing) pair(); });
            return;
        }
        m_code = body.value("code").toString();
        m_device = body.value("device").toString();
        const QUrl url(body.value("url").toString());
        m_pairDeadline = QDateTime::currentDateTimeUtc().addSecs(600);
        if (url.scheme() == "https" || url.host() == "127.0.0.1") QDesktopServices::openUrl(url);
        setStatus(tr("Confirme no navegador · código %1").arg(m_code));
        notify(tr("Abrimos o servidor no navegador. Confira o código %1 e clique em “Conectar este computador”.").arg(m_code));
        m_pairPoll.start();
    });
}

void App::forgetToken(const QString &why)
{
    config().remove("chave");
    m_connect->setText(tr("Conectar ao servidor"));
    setStatus(why);
    notify(tr("Este computador foi desconectado do servidor. Clique no ícone › “Conectar ao servidor”."));
}

void App::onTrack(const Track &in, bool running)
{
    Track cur = in;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (running && cur.valid()) {
        const bool same = m_haveLast && cur.track == m_last.track && cur.artist == m_last.artist;
        if (!same) {
            m_startedAt = cur.hasProgress ? now.addMSecs(-cur.progressMs) : now;
            m_pausedAt = {};
        }
        if (!cur.hasProgress) {
            if (cur.playing && m_pausedAt.isValid()) { m_startedAt = m_startedAt.addMSecs(m_pausedAt.msecsTo(now)); m_pausedAt = {}; }
            else if (!cur.playing && !m_pausedAt.isValid()) m_pausedAt = now;
            cur.progressMs = qMax<qint64>(0, m_startedAt.msecsTo(m_pausedAt.isValid() ? m_pausedAt : now));
        }
        if (same && cur.durationMs == 0) cur.durationMs = m_last.durationMs;
        m_last = cur;
        m_haveLast = true;
    } else if (m_haveLast && m_last.playing) {
        // Pausado (o título volta a ser "Spotify Premium") ou Spotify fechado.
        m_last.playing = false;
        m_pausedAt = now;
    } else if (!m_haveLast) {
        setStatus(running ? tr("Conectado · dê play no Spotify") : tr("Conectado · abra o Spotify"));
    }
    if (m_haveLast) send();
}

void App::send()
{
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QString key = m_last.track + QChar(0) + m_last.artist + QChar(0) + (m_last.playing ? "1" : "0");
    const bool heartbeat = m_last.playing && (!m_lastSent.isValid() || m_lastSent.secsTo(now) > 30);
    if (m_sending || (key == m_lastKey && !heartbeat)) return;
    if (m_backoffSec && m_lastSent.isValid() && m_lastSent.secsTo(now) < m_backoffSec) return;
    const QString tok = token();
    if (tok.isEmpty()) return;
    m_sending = true;
    const Track t = m_last;
    m_api.sendTrack(tok, t, [this, key, t](int status, const QJsonObject &body) {
        m_sending = false;
        m_lastSent = QDateTime::currentDateTimeUtc();
        if (status == 200) {
            m_lastKey = key;
            m_backoffSec = 0;
            setStatus((t.playing ? QStringLiteral("♪ ") : tr("Pausado · ")) + t.artist + QStringLiteral(" — ") + t.track);
        } else if (status == 401) {
            forgetToken(tr("Desconectado do servidor"));
        } else {
            m_backoffSec = m_backoffSec ? qMin(300, m_backoffSec * 2) : 10;
            if (status == 0) setStatus(tr("Sem internet · tentando de novo"));
            else if (status == 422) { m_lastKey = key; setStatus(body.value("error").toString()); }
        }
    });
}
