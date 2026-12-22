#include "library.h"

#include "tags.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QSaveFile>

#include <algorithm>

QString Track::albumKey() const { return byWhom().toLower() + QChar(1) + album.toLower(); }

namespace Library {

namespace {
void walk(const QString &dir, QStringList *out, int depth)
{
    if (depth > 12) return;
    for (const QFileInfo &e : QDir(dir).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (e.fileName().startsWith('.')) continue;
        if (e.isDir()) walk(e.filePath(), out, depth + 1);
        else if (Tags::isAudio(e.fileName())) out->append(e.filePath());
    }
}
} // namespace

QList<Track> scan(const QString &dir, const QList<Track> &cache, const std::function<void(int, int)> &progress)
{
    QStringList files;
    walk(dir, &files, 0);
    QHash<QString, const Track *> known;
    for (const Track &t : cache) known.insert(t.path, &t);
    QList<Track> out;
    const int total = int(files.size());
    for (int i = 0; i < total; ++i) {
        const QFileInfo fi(files[i]);
        const qint64 size = fi.size(), modified = fi.lastModified().toSecsSinceEpoch();
        const Track *k = known.value(files[i]);
        if (k && k->size == size && k->modified == modified) {
            out.append(*k);
        } else {
            Tags::Info tags;
            if (Tags::read(files[i], &tags)) {
                Track t;
                t.path = files[i];
                t.title = tags.title;
                t.artist = tags.artist.isEmpty() ? QObject::tr("Unknown artist") : tags.artist;
                t.album = tags.album.isEmpty() ? fi.dir().dirName() : tags.album;
                t.albumArtist = tags.albumArtist;
                t.year = tags.year;
                t.track = tags.track;
                t.disc = tags.disc;
                t.seconds = tags.seconds;
                t.embeddedCover = !tags.cover.isEmpty();
                t.size = size;
                t.modified = modified;
                out.append(t);
            }
        }
        if (i % 16 == 0 || i + 1 == total) progress(i + 1, total);
    }
    return out;
}

QList<Album> albums(const QList<Track> &tracks)
{
    QMap<QString, Album> map;
    for (int i = 0; i < tracks.size(); ++i) {
        const Track &t = tracks[i];
        Album &a = map[t.albumKey()];
        if (a.key.isEmpty()) {
            a.key = t.albumKey();
            a.title = t.album;
            a.artist = t.byWhom();
        }
        a.tracks.append(i);
        a.seconds += t.seconds;
        if (!a.year) a.year = t.year;
    }
    QList<Album> v = map.values();
    for (Album &a : v)
        std::sort(a.tracks.begin(), a.tracks.end(), [&](int x, int y) {
            const Track &p = tracks[x], &q = tracks[y];
            const auto key = [](const Track &t) { return std::make_tuple(t.disc ? t.disc : 1, t.track ? t.track : INT_MAX); };
            if (key(p) != key(q)) return key(p) < key(q);
            return p.title.toLower() < q.title.toLower();
        });
    std::sort(v.begin(), v.end(), [](const Album &a, const Album &b) {
        if (a.artist.toLower() != b.artist.toLower()) return a.artist.toLower() < b.artist.toLower();
        if (a.year != b.year) return a.year < b.year;
        return a.title.toLower() < b.title.toLower();
    });
    return v;
}

QString coverFile(const QString &trackPath)
{
    const QDir dir = QFileInfo(trackPath).dir();
    for (const char *n : {"cover.jpg", "cover.png", "folder.jpg", "folder.png", "front.jpg", "album.jpg", "Cover.jpg", "Folder.jpg"})
        if (QFileInfo::exists(dir.filePath(QLatin1String(n)))) return dir.filePath(QLatin1String(n));
    return {};
}

QString letters(const QString &title)
{
    QStringList words;
    for (const QString &w : title.split(' ', Qt::SkipEmptyParts))
        if (std::any_of(w.begin(), w.end(), [](QChar c) { return c.isLetterOrNumber(); })) words << w;
    auto first = [](const QString &w) {
        for (QChar c : w) if (c.isLetterOrNumber()) return QString(c).toUpper();
        return QString();
    };
    if (words.isEmpty()) return QStringLiteral("♪");
    if (words.size() == 1) {
        QString s;
        for (QChar c : words[0]) if (c.isLetterOrNumber() && s.size() < 2) s += c;
        return s.toUpper();
    }
    return first(words[0]) + first(words[1]);
}

QString tint(const QString &key)
{
    static const char *colors[] = {"#6366f1", "#0ea5e9", "#14b8a6", "#f59e0b", "#ec4899", "#8b5cf6", "#22c55e", "#ef4444", "#06b6d4", "#f97316"};
    quint32 h = 5381;
    for (char b : key.toUtf8()) h = (h * 33) ^ uchar(b);
    return QLatin1String(colors[h % 10]);
}

QList<Track> loadCache(const QString &file)
{
    QFile f(file);
    QList<Track> out;
    if (!f.open(QIODevice::ReadOnly)) return out;
    for (const QJsonValue v : QJsonDocument::fromJson(f.readAll()).array()) {
        const QJsonObject o = v.toObject();
        Track t;
        t.path = o["path"].toString();
        t.title = o["title"].toString();
        t.artist = o["artist"].toString();
        t.album = o["album"].toString();
        t.albumArtist = o["album_artist"].toString();
        t.year = o["year"].toInt();
        t.track = o["track"].toInt();
        t.disc = o["disc"].toInt();
        t.seconds = o["seconds"].toDouble();
        t.embeddedCover = o["embedded_cover"].toBool();
        t.size = o["size"].toInteger();
        t.modified = o["modified"].toInteger();
        out.append(t);
    }
    return out;
}

void saveCache(const QString &file, const QList<Track> &tracks)
{
    QJsonArray a;
    for (const Track &t : tracks)
        a.append(QJsonObject{{"path", t.path}, {"title", t.title}, {"artist", t.artist}, {"album", t.album},
                             {"album_artist", t.albumArtist}, {"year", t.year}, {"track", t.track}, {"disc", t.disc},
                             {"seconds", t.seconds}, {"embedded_cover", t.embeddedCover}, {"size", t.size}, {"modified", t.modified}});
    QSaveFile f(file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(a).toJson(QJsonDocument::Compact));
        f.commit();
    }
}

} // namespace Library
