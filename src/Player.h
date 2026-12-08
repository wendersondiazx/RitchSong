#pragma once
#include <QObject>
#include <QString>

// O que se sabe da música atual do Spotify.
struct Track {
    QString track;
    QString artist;
    bool playing = false;
    qint64 durationMs = 0;
    qint64 progressMs = 0;
    bool hasProgress = false; // o player informou a posição (senão o app estima)
    bool valid() const { return !track.isEmpty() && !artist.isEmpty(); }
};
Q_DECLARE_METATYPE(Track)

// Lê o Spotify numa thread própria (as chamadas WinRT são bloqueantes e não podem rodar na thread da interface).
class PlayerReader : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
public slots:
    void poll();
signals:
    void read(const Track &track, bool running);
private:
    bool readMediaControls(Track &out, bool &running);
    bool readWindowTitle(Track &out, bool &running);
    bool readMpris(Track &out, bool &running);
    bool m_apartment = false;
};

// "Artista - Música" (título da janela do Spotify).
bool splitTitle(const QString &title, QString &artist, QString &track);
