#pragma once
#include <QAction>
#include <QDateTime>
#include <QElapsedTimer>
#include <QMenu>
#include <QObject>
#include <QPointer>
#include <QSystemTrayIcon>
#include <QThread>
#include <QTimer>
#include "Atualizador.h"
#include "Servidor.h"
#include "Player.h"

// Ícone perto do relógio + laço: lê o Spotify a cada 4 s e envia mudanças ao servidor.
class App : public QObject {
    Q_OBJECT
public:
    explicit App(const QString &server, bool reset, QObject *parent = nullptr);
    ~App() override;
    void showAlreadyRunning();

signals:
    void pollPlayer();

private slots:
    void onTrack(const Track &t, bool running);
    void pair();

private:
    void buildTray();
    void setStatus(const QString &text);
    void notify(const QString &text);
    void send();
    void forgetToken(const QString &why);
    QString token() const;

    ServerClient m_api;
    QSystemTrayIcon m_tray;
    QMenu m_menu;
    QAction *m_status = nullptr, *m_connect = nullptr, *m_auto = nullptr, *m_profile = nullptr;
    QThread m_readerThread;
    QTimer m_tick;
    QTimer m_ping;
    Atualizador *m_updater = nullptr;

    // pareamento
    bool m_pairing = false;
    QString m_code, m_device;
    QDateTime m_pairDeadline;
    QTimer m_pairPoll;

    // música
    Track m_last;
    bool m_haveLast = false;
    QString m_lastKey;
    QDateTime m_lastSent;
    QDateTime m_startedAt, m_pausedAt; // estimativa do progresso quando o player não informa
    int m_backoffSec = 0;
    bool m_sending = false;
};
