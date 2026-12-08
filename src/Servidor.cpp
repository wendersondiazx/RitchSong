#include "Servidor.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSysInfo>

ServerClient::ServerClient(QObject *parent) : QObject(parent)
{
    m_net.setTransferTimeout(12000);
}

void ServerClient::put(const QString &path, const QJsonObject &body, const QString &key, Reply done)
{
    QNetworkRequest req(QUrl(m_server + path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Accept", "application/json");
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("RichSong/%1 (%2; Qt)").arg(QStringLiteral(RICHSONG_VERSION), QSysInfo::productType()));
    if (!key.isEmpty()) req.setRawHeader("X-RichSong-Key", key.toUtf8());
    if (!m_deviceId.isEmpty()) req.setRawHeader("X-RichSong-Device", m_deviceId.toLatin1());
    req.setRawHeader("X-RichSong-OS", QSysInfo::prettyProductName().left(60).toUtf8());
    req.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    QNetworkReply *reply = m_net.put(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [reply, done] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject json = QJsonDocument::fromJson(reply->read(64 * 1024)).object();
        done(status, json); // status 0 = sem conexão
    });
}

void ServerClient::startPairing(const QString &deviceName, Reply done)
{
    put(QStringLiteral("/api/music/desktop"), {{"action", "start"}, {"name", deviceName.left(60)}}, {}, std::move(done));
}

void ServerClient::pollPairing(const QString &code, const QString &device, Reply done)
{
    put(QStringLiteral("/api/music/desktop"), {{"action", "poll"}, {"code", code}, {"device", device}}, {}, std::move(done));
}

void ServerClient::sendTrack(const QString &key, const Track &t, Reply done)
{
    put(QStringLiteral("/api/music/bridge"), {
        {"track", t.track.left(200)}, {"artist", t.artist.left(200)}, {"playing", t.playing},
        {"duration_ms", double(t.durationMs)}, {"progress_ms", double(t.progressMs)}, {"via", "desktop"},
    }, key, std::move(done));
}

void ServerClient::ping(const QString &key, Reply done)
{
    put(QStringLiteral("/api/music/bridge"), {{"ping", true}, {"via", "desktop"}}, key, std::move(done));
}
