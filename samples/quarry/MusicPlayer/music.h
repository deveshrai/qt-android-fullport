// The player, as the QML sees it: the library and its albums, the podcasts and their
// episodes, the queue and what's playing (with Qt Multimedia's QMediaPlayer), the sleep
// timer, and the settings. Scanning, feeds and downloads happen in the background; where
// everything got to is saved, so the app opens where it was left.
#pragma once

#include "library.h"
#include "podcasts.h"

#include <QAudioOutput>
#include <QDateTime>
#include <QHash>
#include <QMediaPlayer>
#include <QObject>
#include <QQuickImageProvider>
#include <QTimer>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;

// The pictures inside audio files: image://cover/<file>.
class CoverProvider : public QQuickImageProvider
{
public:
    CoverProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

class Music : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The library.
    Q_PROPERTY(QVariantList albums READ albums NOTIFY libraryChanged)
    Q_PROPERTY(QVariantList songs READ songs NOTIFY libraryChanged)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY libraryChanged)
    Q_PROPERTY(int openAlbum READ openAlbum WRITE setOpenAlbum NOTIFY libraryChanged)
    Q_PROPERTY(QVariantMap album READ album NOTIFY libraryChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY libraryChanged)
    Q_PROPERTY(QString libraryNote READ libraryNote NOTIFY libraryChanged)
    Q_PROPERTY(QString musicDir READ musicDir NOTIFY libraryChanged)
    // Podcasts.
    Q_PROPERTY(QVariantList shows READ shows NOTIFY showsChanged)
    Q_PROPERTY(int openShow READ openShow WRITE setOpenShow NOTIFY showsChanged)
    Q_PROPERTY(QVariantMap show READ show NOTIFY showsChanged)
    Q_PROPERTY(QString downloadsNote READ downloadsNote NOTIFY showsChanged)
    Q_PROPERTY(bool fetching READ fetching NOTIFY showsChanged)
    // Playing.
    Q_PROPERTY(QVariantMap now READ now NOTIFY nowChanged)
    Q_PROPERTY(QVariantList upNext READ upNext NOTIFY nowChanged)
    Q_PROPERTY(bool shuffle READ shuffle NOTIFY nowChanged)
    Q_PROPERTY(int repeat READ repeat NOTIFY nowChanged) // 0 off, 1 the list, 2 this one
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(double position READ position NOTIFY progressChanged)  // seconds
    Q_PROPERTY(double duration READ duration NOTIFY progressChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(QString sleepNote READ sleepNote NOTIFY sleepChanged)
    Q_PROPERTY(QString toast READ toast NOTIFY toastChanged)
    Q_PROPERTY(bool deleteArmed READ deleteArmed NOTIFY showsChanged)

public:
    explicit Music(QObject *parent = nullptr);
    ~Music() override;

    QVariantList albums() const;
    QVariantList songs() const;
    QString search() const { return m_search; }
    void setSearch(const QString &s);
    int openAlbum() const { return m_openAlbum; }
    void setOpenAlbum(int i);
    QVariantMap album() const;
    bool scanning() const { return m_scanning; }
    QString libraryNote() const;
    QString musicDir() const;
    QVariantList shows() const;
    int openShow() const { return m_openShow; }
    void setOpenShow(int i);
    QVariantMap show() const;
    QString downloadsNote() const;
    bool fetching() const { return m_fetching > 0; }
    QVariantMap now() const;
    QVariantList upNext() const;
    bool shuffle() const { return m_shuffle; }
    int repeat() const { return m_repeat; }
    bool playing() const { return m_player.playbackState() == QMediaPlayer::PlayingState; }
    // Where it's at; before a seek has taken (Android only seeks once it's prepared), where it will be.
    double position() const { return m_pendingSeek >= 0 ? m_pendingSeek / 1000.0 : m_player.position() / 1000.0; }
    double duration() const;
    double volume() const { return m_output.volume(); }
    void setVolume(double v);
    QString sleepNote() const;
    QString toast() const { return m_toast; }
    bool deleteArmed() const { return m_deleteArmed; }

    // Music.
    Q_INVOKABLE void playAlbum(bool shuffled);
    Q_INVOKABLE void playAlbumTrack(int position);
    Q_INVOKABLE void playSong(int position);   // in the Songs list as shown
    // Podcasts.
    Q_INVOKABLE void addFeed(const QString &address);
    Q_INVOKABLE void refreshFeeds();
    Q_INVOKABLE void unsubscribe();
    Q_INVOKABLE void playEpisode(int index);
    Q_INVOKABLE void downloadEpisode(int index);
    Q_INVOKABLE void markEpisode(int index);
    // The controls.
    Q_INVOKABLE void togglePlay();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(double fraction);
    Q_INVOKABLE void skip(int seconds);
    Q_INVOKABLE void toggleShuffle();
    Q_INVOKABLE void cycleRepeat();
    Q_INVOKABLE void playQueueAt(int offset); // in Up next
    Q_INVOKABLE void sleep();
    // Settings.
    Q_INVOKABLE void chooseMusic(const QUrl &folder);
    Q_INVOKABLE void useSamples();
    Q_INVOKABLE void rescan();
    Q_INVOKABLE void loadSample();
    Q_INVOKABLE void deleteDownloads();
    Q_INVOKABLE QString clock(double seconds) const;

signals:
    void libraryChanged();
    void showsChanged();
    void nowChanged();
    void playingChanged();
    void progressChanged();
    void volumeChanged();
    void sleepChanged();
    void toastChanged();

private:
    struct Item
    {
        QString path;        // a song
        QString feed, guid;  // or an episode
        bool isEpisode() const { return !feed.isEmpty(); }
        bool operator==(const Item &o) const { return path == o.path && feed == o.feed && guid == o.guid; }
    };
    QString dataPath(const QString &name) const { return m_data + QLatin1Char('/') + name; }
    QString musicFolder() const;
    QVariantMap trackItem(int track, const QString &number) const;
    QVariantMap itemView(const Item &item) const;
    QString albumCover(const Album &a) const;
    QString showCover(const Show &s) const;
    int albumOf(int track) const;
    QPair<int, int> findEpisode(const QString &feed, const QString &guid) const;
    QList<int> shownSongs() const;
    void keepPlace(bool finished = false);
    bool load(int at, bool play, double start = 0);
    void playList(const QList<Item> &items, int start, bool shuffled);
    void advance(bool byUser);
    void ended();
    void scan();
    void fetch(const QString &feed, bool isNew);
    void fetchArt(int show);
    void saveSettings() const;
    void saveShows() const;
    void showToast(const QString &text);

    QString m_data;
    QList<Track> m_tracks;
    QList<Album> m_albums;
    QList<Show> m_shows;
    QString m_musicDir; // empty: the sample music in the app's folder
    QMediaPlayer m_player;
    QAudioOutput m_output;
    QList<Item> m_queue, m_unshuffled;
    int m_at = 0;
    bool m_shuffle = false;
    int m_repeat = 0;
    qint64 m_pendingSeek = -1;
    double m_knownLength = 0; // the tags' or the feed's, until the player knows
    int m_openAlbum = -1, m_openShow = -1;
    QString m_search;
    bool m_scanning = false;
    int m_scanDone = 0, m_scanTotal = 0;
    int m_fetching = 0;
    QHash<QString, double> m_downloads; // by guid: how far
    QString m_playWhenReady;            // an episode to play once it's downloaded
    QDateTime m_sleepAt;
    bool m_sleepAtEnd = false;
    bool m_deleteArmed = false;
    QString m_toast;
    QTimer m_tick, m_poll;
    QNetworkAccessManager *m_nam = nullptr;
};
