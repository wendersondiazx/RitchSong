#pragma once
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>

// Atualização automática (Windows): consulta o manifesto do servidor, baixa o instalador novo,
// confere o SHA-256 e roda em modo silencioso (/S). O instalador reabre o programa no fim.
//
// Manifesto: GET <servidor>/richsong/update.json
//   {"version":"1.1.0","url":"https://RichSong/downloads/RichSong-Instalador.exe","sha256":"<64 hex>"}
class Atualizador : public QObject {
    Q_OBJECT
public:
    explicit Atualizador(const QString &server, QObject *parent = nullptr);
    void checkNow(bool manual = false);

signals:
    void status(const QString &text);   // para o menu da bandeja
    void installing(const QString &version);

private:
    void download(const QString &version, const QUrl &url, const QByteArray &sha256);
    QNetworkAccessManager m_net;
    QTimer m_timer;
    QString m_server;
    bool m_busy = false;
    bool m_manual = false;
};
