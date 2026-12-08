#include "Player.h"

#include <QDateTime>
#include <QFileInfo>
#include <QHash>
#include <chrono>
#include <iterator>
#include <string>
#include <QStringList>

#ifdef Q_OS_WIN
#include <windows.h>
#endif
#ifndef Q_OS_WIN
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#endif
#ifdef RICHSONG_SMTC
#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
using namespace winrt;
using namespace winrt::Windows::Media::Control;
#endif

bool splitTitle(const QString &title, QString &artist, QString &track)
{
    const int i = title.indexOf(QStringLiteral(" - "));
    if (i <= 0 || i + 3 >= title.size()) return false;
    artist = title.left(i).trimmed();
    track = title.mid(i + 3).trimmed();
    return !artist.isEmpty() && !track.isEmpty();
}

void PlayerReader::poll()
{
    Track t;
    bool running = false;
#ifdef Q_OS_WIN
    if (!readMediaControls(t, running)) readWindowTitle(t, running);
#else
    readMpris(t, running);
#endif
    emit read(t, running);
}

// ---------------------------------------------------------------------------
// Controles de mídia do Windows (o mesmo painel que aparece no volume/tela de bloqueio)
// ---------------------------------------------------------------------------
bool PlayerReader::readMediaControls(Track &out, bool &running)
{
#ifdef RICHSONG_SMTC
    try {
        if (!m_apartment) {
            init_apartment(apartment_type::multi_threaded);
            m_apartment = true;
        }
        static GlobalSystemMediaTransportControlsSessionManager manager{nullptr};
        if (!manager) manager = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
        for (const auto &session : manager.GetSessions()) {
            const QString app = QString::fromWCharArray(session.SourceAppUserModelId().c_str());
            if (!app.contains(QStringLiteral("spotify"), Qt::CaseInsensitive)) continue;
            running = true;
            const auto props = session.TryGetMediaPropertiesAsync().get();
            out.track = QString::fromWCharArray(props.Title().c_str()).trimmed();
            out.artist = QString::fromWCharArray(props.Artist().c_str()).trimmed();
            const auto info = session.GetPlaybackInfo();
            out.playing = info.PlaybackStatus() == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing;
            const auto timeline = session.GetTimelineProperties();
            using ms = std::chrono::milliseconds;
            out.durationMs = std::chrono::duration_cast<ms>(timeline.EndTime() - timeline.StartTime()).count();
            qint64 pos = std::chrono::duration_cast<ms>(timeline.Position() - timeline.StartTime()).count();
            if (out.playing) {
                // A posição é a da última atualização: soma o tempo que passou desde então.
                const auto elapsed = winrt::clock::now() - timeline.LastUpdatedTime();
                const qint64 extra = std::chrono::duration_cast<ms>(elapsed).count();
                if (extra > 0 && extra < 6 * 3600 * 1000) pos += extra;
            }
            if (out.durationMs > 0) {
                out.progressMs = qBound<qint64>(0, pos, out.durationMs);
                out.hasProgress = true;
            }
            return true;
        }
        return false;
    } catch (const winrt::hresult_error &) {
        return false;
    } catch (...) {
        return false;
    }
#else
    Q_UNUSED(out) Q_UNUSED(running)
    return false;
#endif
}

#ifdef Q_OS_WIN
// ---------------------------------------------------------------------------
// Reserva: título da janela do Spotify.exe ("Artista - Música" tocando; "Spotify Premium" pausado)
// ---------------------------------------------------------------------------
namespace {
struct EnumState { QStringList titles; };

bool isSpotify(DWORD pid)
{
    static QHash<DWORD, bool> cache;
    auto it = cache.constFind(pid);
    if (it != cache.constEnd()) return *it;
    bool ok = false;
    if (HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t buf[MAX_PATH * 2];
        DWORD size = DWORD(std::size(buf));
        if (QueryFullProcessImageNameW(h, 0, buf, &size))
            ok = QFileInfo(QString::fromWCharArray(buf, int(size))).fileName().compare(QStringLiteral("Spotify.exe"), Qt::CaseInsensitive) == 0;
        CloseHandle(h);
    }
    if (cache.size() > 2048) cache.clear();
    cache.insert(pid, ok);
    return ok;
}

BOOL CALLBACK enumWindow(HWND hwnd, LPARAM param)
{
    const int n = GetWindowTextLengthW(hwnd);
    if (n <= 0 || n > 512) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!isSpotify(pid)) return TRUE;
    std::wstring buf(size_t(n) + 1, L'\0');
    GetWindowTextW(hwnd, buf.data(), n + 1);
    reinterpret_cast<EnumState *>(param)->titles << QString::fromWCharArray(buf.c_str());
    return TRUE;
}
}

bool PlayerReader::readWindowTitle(Track &out, bool &running)
{
    EnumState state;
    EnumWindows(enumWindow, reinterpret_cast<LPARAM>(&state));
    running = running || !state.titles.isEmpty();
    for (const QString &title : std::as_const(state.titles)) {
        QString artist, track;
        if (splitTitle(title, artist, track)) {
            out.track = track;
            out.artist = artist;
            out.playing = true;
            return true;
        }
    }
    return false;
}
#else
bool PlayerReader::readWindowTitle(Track &, bool &) { return false; }
#endif

// ---------------------------------------------------------------------------
// Linux: MPRIS (o Spotify publica a música no D-Bus da sessão)
// ---------------------------------------------------------------------------
bool PlayerReader::readMpris(Track &out, bool &running)
{
#ifdef Q_OS_WIN
    Q_UNUSED(out) Q_UNUSED(running)
    return false;
#else
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface()) return false;
    static const QStringList names = {QStringLiteral("org.mpris.MediaPlayer2.spotify"), QStringLiteral("org.mpris.MediaPlayer2.spotifyd"), QStringLiteral("org.mpris.MediaPlayer2.ncspot")};
    for (const QString &name : names) {
        if (!bus.interface()->isServiceRegistered(name)) continue;
        QDBusInterface props(name, QStringLiteral("/org/mpris/MediaPlayer2"), QStringLiteral("org.freedesktop.DBus.Properties"), bus);
        props.setTimeout(1500);
        const QDBusReply<QVariantMap> all = props.call(QStringLiteral("GetAll"), QStringLiteral("org.mpris.MediaPlayer2.Player"));
        if (!all.isValid()) continue;
        running = true;
        const QVariantMap player = all.value();
        QVariantMap meta;
        const QVariant raw = player.value(QStringLiteral("Metadata"));
        if (raw.canConvert<QDBusArgument>()) raw.value<QDBusArgument>() >> meta;
        else meta = raw.toMap();
        out.track = meta.value(QStringLiteral("xesam:title")).toString().trimmed();
        out.artist = meta.value(QStringLiteral("xesam:artist")).toStringList().join(QStringLiteral(", ")).trimmed();
        out.playing = player.value(QStringLiteral("PlaybackStatus")).toString() == QStringLiteral("Playing");
        out.durationMs = meta.value(QStringLiteral("mpris:length")).toLongLong() / 1000;
        const qint64 pos = player.value(QStringLiteral("Position")).toLongLong() / 1000;
        if (pos > 0 && out.durationMs > 0) { out.progressMs = qMin(pos, out.durationMs); out.hasProgress = true; }
        return out.valid();
    }
    return false;
#endif
}
