#include "Sistema.h"

#include <windows.h>
#include <dpapi.h>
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
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation); // %LOCALAPPDATA%
    return QDir(base).filePath(QStringLiteral("RichSong/RichSong.exe"));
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
            if (ext != "exe" && ext != "dll" && ext != "qm" && ext != "conf") continue;
            QFile::remove(target);
            if (!QFile::copy(fi.filePath(), target)) { error = QStringLiteral("não copiou ") + fi.fileName(); return false; }
        }
        return true;
    };
    const QString exeName = QFileInfo(QCoreApplication::applicationFilePath()).fileName();
    if (!copyTree(from, to, copyTree)) return false;
    if (exeName.compare(QStringLiteral("RichSong.exe"), Qt::CaseInsensitive) != 0) {
        QFile::remove(installPath());
        QFile::rename(to.filePath(exeName), installPath()); // "RichSong (1).exe" do navegador
    }
    return true;
}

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
