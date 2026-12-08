#pragma once
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <functional>
#include "Player.h"

// Conversa com o servidor: PUT /api/music/desktop (pareamento) e PUT /api/music/bridge (música).
class ServerClient : public QObject {
    Q_OBJECT
public:
    explicit ServerClient(QObject *parent = nullptr);
    void setServer(const QString &server) { m_server = server; }
    QString server() const { return m_server; }

    using Reply = std::function<void(int status, const QJsonObject &body)>;
    void startPairing(const QString &deviceName, Reply done);
    void pollPairing(const QString &code, const QString &device, Reply done);
    void sendTrack(const QString &key, const Track &track, Reply done);
    void ping(const QString &key, Reply done); // "estou ligado": só versão e sistema, sem música
    void setDevice(const QString &id) { m_deviceId = id; }

private:
    void put(const QString &path, const QJsonObject &body, const QString &key, Reply done);
    QNetworkAccessManager m_net;
    QString m_server; // definido em main.cpp (--servidor ou o que a pessoa digitou)
    QString m_deviceId; // aleatório, gerado na instalação; não identifica a pessoa
};
