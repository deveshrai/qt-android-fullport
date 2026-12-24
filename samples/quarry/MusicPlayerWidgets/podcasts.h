// Podcasts: reading a show's feed (RSS 2.0 with the iTunes tags every podcast host writes),
// the shows someone follows with where they got to in each episode, and the episodes'
// files once downloaded.
#pragma once

#include <QList>
#include <QString>

struct Episode
{
    QString guid, title, summary, url;
    qint64 published = 0; // seconds since 1970
    double seconds = 0;
    // Ours, kept across refreshes.
    double position = 0;
    bool played = false;
    QString file;
};

struct Show
{
    QString feed;  // the feed's address: what identifies the show
    QString title, author, description, imageUrl, imageFile;
    QList<Episode> episodes; // newest first
    int left() const; // episodes not heard yet
};

namespace Podcasts {

// Reads a feed's XML into a show; an error message instead when it isn't one.
Show parse(const QString &feed, const QByteArray &xml, QString *error);
// A fresh copy of `old`'s feed, keeping what we knew: where each episode got to, what was
// played and downloaded.
Show merge(const Show &old, Show fresh);
// Show notes are often HTML: their text.
QString plain(const QString &html);
// A file name for an address: short, stable, safe.
QString fileKey(const QString &address);
// The extension an episode's file gets, from its address.
QString extension(const QString &url);
// A feed or a file: a local path for file:// addresses and plain paths, else empty.
QString localPath(const QString &address);

QList<Show> load(const QString &file);
void save(const QString &file, const QList<Show> &shows);

} // namespace Podcasts
