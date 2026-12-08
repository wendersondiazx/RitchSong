#include "Sistema.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <dpapi.h>
#endif
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace {
const char *runKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
}

QString Sistema::installPath()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation); // %LOCALAPPDATA% ou ~/.local/share
#ifdef Q_OS_WIN
    return QDir(base).filePath(QStringLiteral("RichSong/RichSong.exe"));
#else
    return QDir(base).filePath(QStringLiteral("richsong/richsong"));
#endif
}

bool Sistema::isInstalledCopy()
{
    return QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath().compare(
               QFileInfo(installPath()).absoluteFilePath(), Qt::CaseInsensitive) == 0;
}

// Copia o programa (e as DLLs do Qt ao lado dele) para %LOCALAPPDATA%\RichSong.
bool Sistema::installSelf(QString &error)
{
    const QDir from(QCoreApplication::applicationDirPath());
    const QDir to = QFileInfo(installPath()).dir();
    if (!QDir().mkpath(to.path())) { error = QStringLiteral("sem permissão em ") + to.path(); return false; }
    const auto copyTree = [&](const QDir &src, const QDir &dst, auto &&self) -> bool {
        QDir().mkpath(dst.path());
        for (const QFileInfo &fi : src.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
            const QString target = dst.filePath(fi.fileName());
            if (fi.isDir()) {
                if (!self(QDir(fi.filePath()), QDir(target), self)) return false;
                continue;
            }
            // Só o que o programa precisa: exe, dll, plugins do Qt e traduções.
            const QString ext = fi.suffix().toLower();
#ifdef Q_OS_WIN
            if (ext != "exe" && ext != "dll" && ext != "qm" && ext != "conf") continue;
#else
            if (fi.filePath() != QCoreApplication::applicationFilePath()) continue; // Linux: o Qt vem do sistema
#endif
            QFile::remove(target);
            if (!QFile::copy(fi.filePath(), target)) { error = QStringLiteral("não copiou ") + fi.fileName(); return false; }
        }
        return true;
    };
    const QString exeName = QFileInfo(QCoreApplication::applicationFilePath()).fileName();
    if (!copyTree(from, to, copyTree)) return false;
#ifdef Q_OS_WIN
    const QString finalName = QStringLiteral("RichSong.exe");
#else
    const QString finalName = QStringLiteral("richsong");
    QFile::setPermissions(to.filePath(exeName), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | QFile::ReadGroup | QFile::ExeGroup);
#endif
    if (exeName.compare(finalName, Qt::CaseInsensitive) != 0) {
        QFile::remove(installPath());
        QFile::rename(to.filePath(exeName), installPath()); // "RichSong (1).exe" do navegador
    }
    return true;
}

#ifdef Q_OS_WIN
bool Sistema::autostartEnabled()
{
    return QSettings(QString::fromLatin1(runKey), QSettings::NativeFormat).contains(QStringLiteral("RichSong"));
}

void Sistema::setAutostart(bool on, const QString &exe)
{
    QSettings run(QString::fromLatin1(runKey), QSettings::NativeFormat);
    if (on) run.setValue(QStringLiteral("RichSong"), QLatin1Char('"') + QDir::toNativeSeparators(exe) + QLatin1Char('"'));
    else run.remove(QStringLiteral("RichSong"));
}

QString Sistema::protect(const QString &secret)
{
    if (secret.isEmpty()) return {};
    QByteArray raw = secret.toUtf8();
    DATA_BLOB in{DWORD(raw.size()), reinterpret_cast<BYTE *>(raw.data())}, out{};
    if (!CryptProtectData(&in, L"RichSong", nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return {};
    const QByteArray blob(reinterpret_cast<const char *>(out.pbData), int(out.cbData));
    LocalFree(out.pbData);
    return QString::fromLatin1(blob.toBase64());
}

QString Sistema::unprotect(const QString &b64)
{
    if (b64.isEmpty()) return {};
    QByteArray blob = QByteArray::fromBase64(b64.toLatin1());
    DATA_BLOB in{DWORD(blob.size()), reinterpret_cast<BYTE *>(blob.data())}, out{};
    if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) return {};
    const QString s = QString::fromUtf8(reinterpret_cast<const char *>(out.pbData), int(out.cbData));
    LocalFree(out.pbData);
    return s;
}
#else
namespace {
QString desktopFile() { return QDir(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation)).filePath(QStringLiteral("autostart/richsong.desktop")); }
}
bool Sistema::autostartEnabled() { return QFile::exists(desktopFile()); }
void Sistema::setAutostart(bool on, const QString &exe)
{
    if (!on) { QFile::remove(desktopFile()); return; }
    QDir().mkpath(QFileInfo(desktopFile()).path());
    QFile f(desktopFile());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=RichSong\nComment=Mostra no servidor a música do Spotify\nExec=\"%1\"\nTerminal=false\nX-GNOME-Autostart-enabled=true\n").arg(exe).toUtf8());
}
// Linux: sem DPAPI. A chave fica no arquivo de configuração do usuário com permissão 600.
QString Sistema::protect(const QString &secret) { return secret.isEmpty() ? QString() : QStringLiteral("p:") + QString::fromLatin1(secret.toUtf8().toBase64()); }
QString Sistema::unprotect(const QString &blob) { return blob.startsWith(QStringLiteral("p:")) ? QString::fromUtf8(QByteArray::fromBase64(blob.mid(2).toLatin1())) : QString(); }
#endif

void Sistema::lockDown(const QString &file)
{
#ifdef Q_OS_WIN
    Q_UNUSED(file)
#else
    QFile::setPermissions(file, QFile::ReadOwner | QFile::WriteOwner);
#endif
}
