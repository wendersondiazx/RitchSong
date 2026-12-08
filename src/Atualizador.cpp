#include "Atualizador.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QVersionNumber>

Atualizador::Atualizador(const QString &server, QObject *parent) : QObject(parent), m_server(server)
{
    m_net.setTransferTimeout(120000);
    m_timer.setInterval(6 * 60 * 60 * 1000); // a cada 6 horas
    connect(&m_timer, &QTimer::timeout, this, [this] { checkNow(); });
#ifdef Q_OS_WIN
    m_timer.start();
    QTimer::singleShot(90 * 1000, this, [this] { checkNow(); }); // 1,5 min depois de abrir
#endif
}

void Atualizador::checkNow(bool manual)
{
#ifndef Q_OS_WIN
    if (manual) emit status(tr("Atualização automática só no Windows. Versão %1.").arg(QStringLiteral(RICHSONG_VERSION)));
    return;
#endif
    if (m_busy) return;
    m_manual = manual;
    m_busy = true;
    QNetworkRequest req(QUrl(m_server + QStringLiteral("/richsong/update.json")));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("RichSong/%1 (update)").arg(QStringLiteral(RICHSONG_VERSION)));
    req.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    QNetworkReply *reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const QJsonObject m = QJsonDocument::fromJson(reply->read(16 * 1024)).object();
        const QString version = m.value("version").toString();
        const QUrl url(m.value("url").toString());
        const QByteArray sha = m.value("sha256").toString().toLatin1().toLower();
        const QVersionNumber remote = QVersionNumber::fromString(version), local = QVersionNumber::fromString(QStringLiteral(RICHSONG_VERSION));
        // Só baixa do próprio servidor, por HTTPS, com hash válido e versão maior.
        const bool sameHost = url.isValid() && url.scheme() == QStringLiteral("https") && url.host() == QUrl(m_server).host();
        if (reply->error() != QNetworkReply::NoError || remote.isNull() || remote <= local || !sameHost
            || !QRegularExpression(QStringLiteral("^[a-f0-9]{64}$")).match(QString::fromLatin1(sha)).hasMatch()) {
            m_busy = false;
            if (m_manual) emit status(reply->error() == QNetworkReply::NoError ? tr("Você já tem a versão mais nova (%1)").arg(QStringLiteral(RICHSONG_VERSION)) : tr("Não deu para procurar atualização agora"));
            return;
        }
        download(version, url, sha);
    });
}

void Atualizador::download(const QString &version, const QUrl &url, const QByteArray &sha256)
{
    emit status(tr("Baixando a versão %1…").arg(version));
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("RichSong/%1 (update)").arg(QStringLiteral(RICHSONG_VERSION)));
    req.setMaximumRedirectsAllowed(0);
    QNetworkReply *reply = m_net.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, version, sha256] {
        reply->deleteLater();
        const QByteArray data = reply->readAll();
        m_busy = false;
        if (reply->error() != QNetworkReply::NoError || data.size() < 1024 || data.size() > 200 * 1024 * 1024) return;
        if (QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex() != sha256) return; // arquivo adulterado ou incompleto
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        const QString file = QDir(dir).filePath(QStringLiteral("RichSong-Atualizacao-%1.exe").arg(version));
        QFile f(file);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) || f.write(data) != data.size()) return;
        f.close();
        emit installing(version);
        if (QProcess::startDetached(file, {QStringLiteral("/S")})) QTimer::singleShot(800, qApp, &QApplication::quit);
    });
}
