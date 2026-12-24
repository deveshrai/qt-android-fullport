// The player, as the pages see it: the library and its albums, the podcasts and their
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
#include <QTimer>
#include <QVariant>

class QNetworkAccessManager;

class Music : public QObject
{
    Q_OBJECT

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
    void playAlbum(bool shuffled);
    void playAlbumTrack(int position);
    void playSong(int position);   // in the Songs list as shown
    // Podcasts.
    void addFeed(const QString &address);
    void refreshFeeds();
    void unsubscribe();
    void playEpisode(int index);
    void downloadEpisode(int index);
    void markEpisode(int index);
    // The controls.
    void togglePlay();
    void next();
    void previous();
    void seek(double fraction);
    void skip(int seconds);
    void toggleShuffle();
    void cycleRepeat();
    void playQueueAt(int offset); // in Up next
    void sleep();
    // Settings.
    void chooseMusic(const QUrl &folder);
    void useSamples();
    void rescan();
    void loadSample();
    void deleteDownloads();
    QString clock(double seconds) const;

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
