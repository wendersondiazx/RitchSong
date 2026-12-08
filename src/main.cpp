// RichSong (Windows e Linux): fica perto do relógio e mostra no perfil do servidor a música do Spotify do computador.
#include <QApplication>
#include <QCommandLineParser>
#include <QInputDialog>
#include <QLineEdit>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include "App.h"
#include "Sistema.h"

int main(int argc, char *argv[])
{
    QApplication qapp(argc, argv);
    QApplication::setApplicationName(QStringLiteral("RichSong"));
    QApplication::setApplicationVersion(QStringLiteral(RICHSONG_VERSION));
    QApplication::setOrganizationName(QStringLiteral("RichSong"));
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icone-256.png")));

    QCommandLineParser args;
    args.addOptions({
        {"reconectar", "Esquece a conexão atual e conecta de novo."},
        {"desinstalar", "Remove a inicialização automática e a conexão."},
        {"sem-instalar", "Não copia o programa nem liga a inicialização automática."},
        {"servidor", "Endereço do servidor.", "url"},
    });
    args.addHelpOption();
    args.process(qapp);

    if (args.isSet("desinstalar")) {
        Sistema::setAutostart(false, {});
        QSettings(QStringLiteral("RichSong"), QStringLiteral("RichSong")).clear();
        QMessageBox::information(nullptr, QStringLiteral("RichSong"), QObject::tr("Pronto. O RichSong não inicia mais com o computador e este computador foi desconectado."));
        return 0;
    }

    // Uma cópia por vez: se já está rodando, avisa a outra e sai.
    const QString name = QStringLiteral("RichSong-") + qEnvironmentVariable("USERNAME", qEnvironmentVariable("USER"));
    {
        QLocalSocket probe;
        probe.connectToServer(name);
        if (probe.waitForConnected(400)) { probe.write("mostrar"); probe.waitForBytesWritten(400); return 0; }
    }

    // Aberto de Downloads: instala em %LOCALAPPDATA% e liga a inicialização automática.
    if (!args.isSet("sem-instalar")) {
        const bool wantAuto = QSettings(QStringLiteral("RichSong"), QStringLiteral("RichSong")).value("iniciar", true).toBool();
        if (!Sistema::isInstalledCopy()) {
            QString error;
            if (Sistema::installSelf(error)) {
                if (wantAuto) Sistema::setAutostart(true, Sistema::installPath());
                QStringList pass;
                if (args.isSet("reconectar")) pass << "--reconectar";
                if (args.isSet("servidor")) pass << "--servidor" << args.value("servidor");
                if (QProcess::startDetached(Sistema::installPath(), pass)) return 0;
            } else if (wantAuto) {
                Sistema::setAutostart(true, QApplication::applicationFilePath());
            }
        } else if (wantAuto) {
            Sistema::setAutostart(true, Sistema::installPath());
        }
    }

    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        QMessageBox::warning(nullptr, QStringLiteral("RichSong"), QObject::tr("A área de notificação (bandeja do sistema) não está disponível."));
    }

    // Servidor: --servidor URL, ou o salvo da última vez, ou pergunta na primeira execução.
    QSettings saved(QStringLiteral("RichSong"), QStringLiteral("RichSong"));
    const auto valid = [](QString s) { s = s.trimmed(); while (s.endsWith('/')) s.chop(1); return (s.startsWith("https://") || s.startsWith("http://127.0.0.1") || s.startsWith("http://localhost")) ? s : QString(); };
    QString server = valid(args.value("servidor"));
    if (server.isEmpty()) server = valid(saved.value("servidor").toString());
    while (server.isEmpty()) {
        bool ok = false;
        const QString typed = QInputDialog::getText(nullptr, QStringLiteral("RichSong"),
            QObject::tr("Endereço do servidor que vai receber a sua música (https://…):"), QLineEdit::Normal, QStringLiteral("https://"), &ok);
        if (!ok) return 0;
        server = valid(typed);
    }
    saved.setValue("servidor", server);

    App app(server, args.isSet("reconectar"));

    QLocalServer::removeServer(name);
    QLocalServer single;
    single.setSocketOptions(QLocalServer::UserAccessOption);
    single.listen(name);
    QObject::connect(&single, &QLocalServer::newConnection, &app, [&] {
        while (QLocalSocket *s = single.nextPendingConnection()) { s->deleteLater(); app.showAlreadyRunning(); }
    });
    return qapp.exec();
}
