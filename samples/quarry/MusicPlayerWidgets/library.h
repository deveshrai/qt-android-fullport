// The music library: the audio files in a folder (and the folders inside it), their tags,
// grouped into albums. Tags are kept in a cache file, so only new or changed files are read
// again.
#pragma once

#include <QList>
#include <QString>

#include <functional>

struct Track
{
    QString path, title, artist, album, albumArtist;
    int year = 0, track = 0, disc = 0;
    double seconds = 0;
    bool embeddedCover = false; // the file has a picture inside it
    QString coverFile;          // a picture beside it (cover.jpg…), found when its folder was read
    qint64 size = 0, modified = 0; // the file as it was when read, for the cache

    QString albumKey() const;
    // Who the album is by: the album artist, else the artist.
    QString byWhom() const { return albumArtist.isEmpty() ? artist : albumArtist; }
};

struct Album
{
    QString key, title, artist;
    int year = 0;
    QList<int> tracks; // in disc and track order
    double seconds = 0;
};

namespace Library {

// Reads the folder, using `cache` for files that haven't changed; `progress(done, total)`
// as it goes. For a background thread.
QList<Track> scan(const QString &dir, const QList<Track> &cache, const std::function<void(int, int)> &progress);
// The tracks grouped into albums, sorted by artist, then year, then title.
QList<Album> albums(const QList<Track> &tracks);
// A picture file beside a track (cover.jpg and the like), or empty.
QString coverFile(const Track &track);
// Two letters for an album without a picture, and a colour that's the same every time.
QString letters(const QString &title);
QString tint(const QString &key);

QList<Track> loadCache(const QString &file);
void saveCache(const QString &file, const QList<Track> &tracks);

} // namespace Library
