#include "library.h"

#include "exif.h"
#include "sample.h"

#include <QCryptographicHash>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QStandardPaths>
#include <QThread>
#include <QTimeZone>

#include <algorithm>

// ---- The grid's rows ----

QVariant PhotoRows::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const Row &r = m_rows.at(index.row());
    switch (role) {
    case HeaderRole: return r.header;
    case TitleRole: return r.title;
    case NoteRole: return r.note;
    case IdsRole: return r.ids;
    default: return {};
    }
}

QHash<int, QByteArray> PhotoRows::roleNames() const
{
    return {{HeaderRole, "header"}, {TitleRole, "title"}, {NoteRole, "note"}, {IdsRole, "ids"}};
}

void PhotoRows::set(QList<Row> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
}

// ---- Reading photos ----

namespace {

const QStringList kPatterns{QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"),
                            QStringLiteral("*.webp"), QStringLiteral("*.gif"), QStringLiteral("*.tif"),
                            QStringLiteral("*.tiff"), QStringLiteral("*.bmp")};

bool isPhoto(const QString &name)
{
    const QString lower = name.toLower();
    for (const QString &p : kPatterns)
        if (lower.endsWith(p.mid(1)))
            return true;
    return false;
}

// Every photo under a folder (not in hidden folders such as .trash), up to 16 deep.
void walk(const QString &dir, QStringList &out, int depth = 0)
{
    if (depth > 16)
        return;
    const QFileInfoList entries = QDir(dir).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QFileInfo &fi : entries) {
        if (fi.fileName().startsWith(QLatin1Char('.')))
            continue;
        if (fi.isDir())
            walk(fi.filePath(), out, depth + 1);
        else if (isPhoto(fi.fileName()))
            out << fi.filePath();
    }
}

Photo readPhoto(const QString &path, qint64 size, qint64 modified)
{
    Photo p;
    p.path = path;
    p.size = size;
    p.modified = modified;
    p.taken = modified;
    QImageReader reader(path);
    reader.setAutoTransform(false);
    const QSize s = reader.size();
    p.width = s.width();
    p.height = s.height();
    QFile f(path);
    if (f.open(QIODevice::ReadOnly)) {
        const Exif::Info e = Exif::read(f.read(128 * 1024));
        if (e.taken.isValid()) {
            p.taken = e.taken.toSecsSinceEpoch();
            p.fromExif = true;
        }
        p.camera = e.camera;
        p.lens = e.lens;
        p.exposure = e.exposure;
        p.orientation = e.orientation;
        if (e.gps) {
            p.hasGps = true;
            p.lat = e.gps->first;
            p.lon = e.gps->second;
        }
    }
    return p;
}

QJsonObject toJson(const Photo &p)
{
    QJsonObject o{{QStringLiteral("path"), p.path}, {QStringLiteral("taken"), p.taken},
                  {QStringLiteral("exif"), p.fromExif}, {QStringLiteral("w"), p.width},
                  {QStringLiteral("h"), p.height}, {QStringLiteral("size"), p.size},
                  {QStringLiteral("mod"), p.modified}, {QStringLiteral("camera"), p.camera},
                  {QStringLiteral("lens"), p.lens}, {QStringLiteral("exposure"), p.exposure},
                  {QStringLiteral("orient"), p.orientation}};
    if (p.hasGps)
        o.insert(QStringLiteral("gps"), QJsonArray{p.lat, p.lon});
    return o;
}

Photo fromJson(const QJsonObject &o)
{
    Photo p;
    p.path = o.value(QStringLiteral("path")).toString();
    p.taken = qint64(o.value(QStringLiteral("taken")).toDouble());
    p.fromExif = o.value(QStringLiteral("exif")).toBool();
    p.width = o.value(QStringLiteral("w")).toInt();
    p.height = o.value(QStringLiteral("h")).toInt();
    p.size = qint64(o.value(QStringLiteral("size")).toDouble());
    p.modified = qint64(o.value(QStringLiteral("mod")).toDouble());
    p.camera = o.value(QStringLiteral("camera")).toString();
    p.lens = o.value(QStringLiteral("lens")).toString();
    p.exposure = o.value(QStringLiteral("exposure")).toString();
    p.orientation = o.value(QStringLiteral("orient")).toInt(1);
    const QJsonArray gps = o.value(QStringLiteral("gps")).toArray();
    if (gps.size() == 2) {
        p.hasGps = true;
        p.lat = gps.at(0).toDouble();
        p.lon = gps.at(1).toDouble();
    }
    return p;
}

QString thousands(qsizetype n)
{
    return QLocale(QLocale::English).toString(qlonglong(n));
}

QString photosWord(qsizetype n)
{
    return n == 1 ? QObject::tr("1 photo") : QObject::tr("%1 photos").arg(thousands(n));
}

QString fileSize(qint64 n)
{
    if (n < 1024)
        return QObject::tr("%1 bytes").arg(n);
    if (n < 1024 * 1024)
        return QStringLiteral("%1 KB").arg(qRound(n / 1024.0));
    if (n < 1024ll * 1024 * 1024)
        return QStringLiteral("%1 MB").arg(n / (1024.0 * 1024), 0, 'f', 1);
    return QStringLiteral("%1 GB").arg(n / (1024.0 * 1024 * 1024), 0, 'f', 1);
}

QDateTime when(qint64 secs)
{
    return QDateTime::fromSecsSinceEpoch(secs, QTimeZone::UTC);
}

QByteArray fileHash(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    QCryptographicHash h(QCryptographicHash::Sha1);
    h.addData(&f);
    return h.result();
}

QString localPath(const QUrl &url)
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString(); // content: on Android
}

} // namespace

// ---- The library ----

Library::Library(QObject *parent)
    : QObject(parent)
{
    m_dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(m_dir);
    load();
    // The cache: the library as last seen, shown at once while it's looked at again.
    QFile cache(m_dir + QStringLiteral("/library.json"));
    if (cache.open(QIODevice::ReadOnly)) {
        const QJsonArray a = QJsonDocument::fromJson(cache.readAll()).array();
        for (const QJsonValue &v : a)
            m_photos << fromJson(v.toObject());
        for (int i = 0; i < m_photos.size(); ++i)
            m_byPath.insert(m_photos.at(i).path, i);
    }
    rebuild();
    if (m_folders.isEmpty() && !QFile::exists(m_dir + QStringLiteral("/store.json")))
        addSamples(); // first start: something to look at
    else
        scan();
}

Library::~Library()
{
    m_quit = true;
    for (QThread *t : std::as_const(m_workers)) {
        t->wait();
        delete t;
    }
}

void Library::load()
{
    QFile f(m_dir + QStringLiteral("/store.json"));
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    for (const QJsonValue &v : o.value(QStringLiteral("folders")).toArray())
        m_folders << v.toString();
    for (const QJsonValue &v : o.value(QStringLiteral("favorites")).toArray())
        m_favorites.insert(v.toString());
    for (const QJsonValue &v : o.value(QStringLiteral("albums")).toArray()) {
        Album a;
        a.name = v.toObject().value(QStringLiteral("name")).toString();
        for (const QJsonValue &p : v.toObject().value(QStringLiteral("photos")).toArray())
            a.photos << p.toString();
        m_albums << a;
    }
    const QJsonObject turns = o.value(QStringLiteral("turns")).toObject();
    for (auto it = turns.begin(); it != turns.end(); ++it)
        m_turns.insert(it.key(), it.value().toInt());
}

void Library::save() const
{
    QJsonArray folders, favorites, albums;
    for (const QString &f : m_folders)
        folders << f;
    QStringList favs(m_favorites.begin(), m_favorites.end());
    favs.sort();
    for (const QString &f : favs)
        favorites << f;
    for (const Album &a : m_albums)
        albums << QJsonObject{{QStringLiteral("name"), a.name}, {QStringLiteral("photos"), QJsonArray::fromStringList(a.photos)}};
    QJsonObject turns;
    for (auto it = m_turns.begin(); it != m_turns.end(); ++it)
        turns.insert(it.key(), it.value());
    const QJsonObject o{{QStringLiteral("folders"), folders}, {QStringLiteral("favorites"), favorites},
                        {QStringLiteral("albums"), albums}, {QStringLiteral("turns"), turns}};
    QFile f(m_dir + QStringLiteral("/store.json.tmp"));
    if (f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(o).toJson()) > 0) {
        f.close();
        QFile::remove(m_dir + QStringLiteral("/store.json"));
        f.rename(m_dir + QStringLiteral("/store.json"));
    }
}

void Library::setBusy(bool busy, const QString &note)
{
    m_busy = busy;
    m_busyNote = note;
    emit busyChanged();
}

// Looks at the folders again on a worker thread: new or changed files are read, the rest
// come from the cache.
void Library::scan(const QString &afterwards)
{
    setBusy(true, tr("Looking for photos…"));
    const QStringList folders = m_folders;
    QHash<QString, Photo> known;
    for (const Photo &p : std::as_const(m_photos))
        known.insert(p.path, p);
    QThread *t = QThread::create([this, folders, known, afterwards] {
        QStringList files;
        for (const QString &f : folders)
            walk(f, files);
        files.sort();
        files.removeDuplicates();
        QList<Photo> out;
        out.reserve(files.size());
        for (int i = 0; i < files.size() && !m_quit; ++i) {
            const QFileInfo fi(files.at(i));
            const qint64 size = fi.size(), modified = fi.lastModified().toSecsSinceEpoch();
            const auto k = known.constFind(files.at(i));
            out << ((k != known.cend() && k->size == size && k->modified == modified) ? *k : readPhoto(files.at(i), size, modified));
            if (i % 50 == 0)
                QMetaObject::invokeMethod(this, [this, i, n = files.size()] {
                    setBusy(true, tr("Reading photos… %1 of %2").arg(thousands(i)).arg(thousands(n)));
                }, Qt::QueuedConnection);
        }
        std::sort(out.begin(), out.end(), [](const Photo &a, const Photo &b) {
            return a.taken != b.taken ? a.taken > b.taken : a.path < b.path;
        });
        if (!m_quit)
            QMetaObject::invokeMethod(this, [this, out, afterwards] { applyScan(out, afterwards); }, Qt::QueuedConnection);
    });
    m_workers << t;
    t->start();
}

void Library::applyScan(QList<Photo> photos, const QString &afterwards)
{
    m_photos = std::move(photos);
    m_byPath.clear();
    for (int i = 0; i < m_photos.size(); ++i)
        m_byPath.insert(m_photos.at(i).path, i);
    m_picked.clear();
    QJsonArray a;
    for (const Photo &p : std::as_const(m_photos))
        a << toJson(p);
    QFile f(m_dir + QStringLiteral("/library.json"));
    if (f.open(QIODevice::WriteOnly))
        f.write(QJsonDocument(a).toJson(QJsonDocument::Compact));
    setBusy(false);
    rebuild();
    emit photosChanged();
    emit pickedChanged();
    emit revisionChanged();
    if (!afterwards.isEmpty())
        emit toast(afterwards);
    if (std::exchange(m_dupsAfterScan, false))
        findDuplicates();
}

QString Library::note() const
{
    if (m_photos.isEmpty())
        return tr("No photos");
    const int newest = when(m_photos.first().taken).date().year(), oldest = when(m_photos.last().taken).date().year();
    return photosWord(m_photos.size()) + QStringLiteral(" · ")
           + (newest == oldest ? QString::number(newest) : QStringLiteral("%1–%2").arg(oldest).arg(newest));
}

void Library::setColumns(int columns)
{
    columns = std::max(1, columns);
    if (columns == m_columns)
        return;
    m_columns = columns;
    emit columnsChanged();
    rebuild();
}

void Library::setScope(int scope)
{
    if (scope < -1 || scope > m_albums.size())
        scope = -1;
    m_scope = scope;
    m_picked.clear();
    m_picking = false;
    emit pickedChanged();
    rebuild();
}

QString Library::title() const
{
    if (m_scope == 0)
        return tr("Favourites");
    if (m_scope > 0 && m_scope <= m_albums.size())
        return m_albums.at(m_scope - 1).name;
    return tr("Library");
}

QList<int> Library::scopePhotos() const
{
    QList<int> ids;
    if (m_scope < 0) {
        ids.resize(m_photos.size());
        std::iota(ids.begin(), ids.end(), 0);
    } else if (m_scope == 0) {
        for (int i = 0; i < m_photos.size(); ++i)
            if (m_favorites.contains(m_photos.at(i).path))
                ids << i;
    } else if (m_scope <= m_albums.size()) {
        for (const QString &p : m_albums.at(m_scope - 1).photos)
            if (auto it = m_byPath.constFind(p); it != m_byPath.cend())
                ids << *it;
        std::sort(ids.begin(), ids.end()); // newest first, as the library
    }
    return ids;
}

// The rows: a heading per month ("December 2026 · 2 photos"), then its photos, `columns` a row.
void Library::rebuild()
{
    m_scoped = scopePhotos();
    QList<PhotoRows::Row> rows;
    const QLocale en(QLocale::English);
    int i = 0;
    while (i < m_scoped.size()) {
        const QDate month = when(m_photos.at(m_scoped.at(i)).taken).date();
        int j = i;
        while (j < m_scoped.size()) {
            const QDate d = when(m_photos.at(m_scoped.at(j)).taken).date();
            if (d.year() != month.year() || d.month() != month.month())
                break;
            ++j;
        }
        rows << PhotoRows::Row{true, en.toString(month, QStringLiteral("MMMM yyyy")), photosWord(j - i), {}};
        for (int k = i; k < j; k += m_columns) {
            PhotoRows::Row r;
            for (int c = k; c < std::min(j, k + m_columns); ++c)
                r.ids << m_scoped.at(c);
            rows << r;
        }
        i = j;
    }
    m_rows.set(rows);
    emit scopeChanged();
}

void Library::changed()
{
    save();
    ++m_revision;
    emit revisionChanged();
}

QVariantList Library::albums() const
{
    auto cover = [this](const QList<int> &ids) { return ids.isEmpty() ? QString() : thumb(ids.first()); };
    QVariantList out;
    QList<int> favs;
    for (int i = 0; i < m_photos.size(); ++i)
        if (m_favorites.contains(m_photos.at(i).path))
            favs << i;
    out << QVariantMap{{QStringLiteral("index"), 0}, {QStringLiteral("name"), tr("Favourites")},
                       {QStringLiteral("note"), photosWord(favs.size())}, {QStringLiteral("cover"), cover(favs)}};
    for (int a = 0; a < m_albums.size(); ++a) {
        QList<int> ids;
        for (const QString &p : m_albums.at(a).photos)
            if (auto it = m_byPath.constFind(p); it != m_byPath.cend())
                ids << *it;
        std::sort(ids.begin(), ids.end());
        out << QVariantMap{{QStringLiteral("index"), a + 1}, {QStringLiteral("name"), m_albums.at(a).name},
                           {QStringLiteral("note"), photosWord(ids.size())}, {QStringLiteral("cover"), cover(ids)}};
    }
    return out;
}

// ---- A photo ----

QString Library::thumb(int id) const
{
    if (id < 0 || id >= m_photos.size())
        return {};
    const Photo &p = m_photos.at(id);
    // The turns and the file's stamp are in the name: a turn or an edit is a new picture.
    return QStringLiteral("image://thumbs/%1/%2-%3/").arg(m_turns.value(p.path)).arg(p.size).arg(p.modified)
           + QString::fromLatin1(QUrl::toPercentEncoding(p.path));
}

QUrl Library::url(int id) const
{
    if (id < 0 || id >= m_photos.size())
        return {};
    const QString &p = m_photos.at(id).path;
    return p.startsWith(QStringLiteral("content:")) ? QUrl(p) : QUrl::fromLocalFile(p);
}

QString Library::tilde(const QString &path) const
{
    const QString home = QDir::homePath();
    return path.startsWith(home + QLatin1Char('/')) ? QStringLiteral("~") + path.mid(home.size()) : path;
}

QVariantMap Library::info(int id) const
{
    if (id < 0 || id >= m_photos.size())
        return {};
    const Photo &p = m_photos.at(id);
    const QLocale en(QLocale::English);
    const QDateTime t = when(p.taken);
    const QSize s = p.shown();
    QStringList inAlbums;
    for (const Album &a : m_albums)
        if (a.photos.contains(p.path))
            inAlbums << a.name;
    return {{QStringLiteral("id"), id},
            {QStringLiteral("name"), QFileInfo(p.path).fileName()},
            {QStringLiteral("taken"), en.toString(t, QStringLiteral("dddd, MMMM d, yyyy · HH:mm"))},
            {QStringLiteral("camera"), p.camera + (p.lens.isEmpty() ? QString() : QStringLiteral(" · ") + p.lens)},
            {QStringLiteral("exposure"), p.exposure},
            {QStringLiteral("size"), QStringLiteral("%1 × %2 · %3").arg(s.width()).arg(s.height()).arg(fileSize(p.size))},
            {QStringLiteral("place"), p.hasGps ? QStringLiteral("%1, %2").arg(p.lat, 0, 'f', 4).arg(p.lon, 0, 'f', 4) : QString()},
            {QStringLiteral("albums"), inAlbums.join(QStringLiteral(", "))},
            {QStringLiteral("file"), tilde(p.path)},
            {QStringLiteral("aspect"), s.height() > 0 ? double(s.width()) / s.height() : 1.0}};
}

bool Library::isFavorite(int id) const
{
    return id >= 0 && id < m_photos.size() && m_favorites.contains(m_photos.at(id).path);
}

int Library::turns(int id) const
{
    return id >= 0 && id < m_photos.size() ? m_turns.value(m_photos.at(id).path) : 0;
}

int Library::idAt(int position) const
{
    return position >= 0 && position < m_scoped.size() ? m_scoped.at(position) : -1;
}

int Library::positionOf(int id) const
{
    return int(m_scoped.indexOf(id));
}

void Library::toggleFavorite(int id)
{
    if (id < 0 || id >= m_photos.size())
        return;
    const QString &p = m_photos.at(id).path;
    if (!m_favorites.remove(p))
        m_favorites.insert(p);
    changed();
    if (m_scope == 0)
        rebuild();
}

void Library::turn(int id)
{
    if (id < 0 || id >= m_photos.size())
        return;
    const QString &p = m_photos.at(id).path;
    const int t = (m_turns.value(p) + 1) % 4;
    if (t)
        m_turns.insert(p, t);
    else
        m_turns.remove(p);
    changed();
}

void Library::forget(const QString &path)
{
    m_favorites.remove(path);
    m_turns.remove(path);
    for (Album &a : m_albums)
        a.photos.removeAll(path);
}

// Moves photos to a .trash folder in their library folder (the library doesn't show it; a
// file manager does).
int Library::trash(const QVariantList &ids)
{
    int n = 0;
    QSet<int> gone;
    for (const QVariant &v : ids) {
        const int id = v.toInt();
        if (id < 0 || id >= m_photos.size())
            continue;
        const QString path = m_photos.at(id).path;
        QString root = QFileInfo(path).path();
        for (const QString &f : std::as_const(m_folders))
            if (path.startsWith(f + QLatin1Char('/')))
                root = f;
        const QString dir = root + QStringLiteral("/.trash");
        QDir().mkpath(dir);
        const QString name = QFileInfo(path).fileName();
        QString to = dir + QLatin1Char('/') + name;
        for (int k = 2; QFile::exists(to); ++k)
            to = dir + QStringLiteral("/%1 %2").arg(k).arg(name);
        if (QFile::rename(path, to) || (QFile::copy(path, to) && QFile::remove(path))) {
            forget(path);
            gone.insert(id);
            ++n;
        }
    }
    if (n) {
        QList<Photo> kept;
        for (int i = 0; i < m_photos.size(); ++i)
            if (!gone.contains(i))
                kept << m_photos.at(i);
        save();
        applyScan(kept, {});
        ++m_revision;
        emit revisionChanged();
    }
    return n;
}

int Library::addToAlbum(const QString &name, const QVariantList &ids)
{
    const QString n = name.trimmed();
    if (n.isEmpty())
        return 0;
    int a = 0;
    while (a < m_albums.size() && m_albums.at(a).name.compare(n, Qt::CaseInsensitive) != 0)
        ++a;
    if (a == m_albums.size())
        m_albums << Album{n, {}};
    int added = 0;
    for (const QVariant &v : ids) {
        const int id = v.toInt();
        if (id < 0 || id >= m_photos.size() || m_albums[a].photos.contains(m_photos.at(id).path))
            continue;
        m_albums[a].photos << m_photos.at(id).path;
        ++added;
    }
    changed();
    return added;
}

int Library::takeOut(const QVariantList &ids)
{
    if (m_scope < 0)
        return 0;
    int n = 0;
    for (const QVariant &v : ids) {
        const int id = v.toInt();
        if (id < 0 || id >= m_photos.size())
            continue;
        const QString &p = m_photos.at(id).path;
        n += m_scope == 0 ? int(m_favorites.remove(p)) : int(m_albums[m_scope - 1].photos.removeAll(p));
    }
    changed();
    m_picked.clear();
    emit pickedChanged();
    rebuild();
    return n;
}

void Library::startPicking()
{
    m_picking = true;
    m_picked.clear();
    emit pickedChanged();
}

void Library::stopPicking()
{
    m_picking = false;
    m_picked.clear();
    emit pickedChanged();
}

void Library::togglePicked(int id)
{
    if (!m_picked.remove(id))
        m_picked.insert(id);
    emit pickedChanged();
}

QVariantList Library::picked() const
{
    QList<int> ids(m_picked.begin(), m_picked.end());
    std::sort(ids.begin(), ids.end());
    QVariantList out;
    for (int id : ids)
        out << id;
    return out;
}

// ---- Folders ----

QStringList Library::folders() const
{
    QStringList out;
    for (const QString &f : m_folders)
        out << tilde(f);
    return out;
}

void Library::addFolder(const QUrl &folder)
{
    const QString f = localPath(folder);
    if (f.isEmpty() || m_folders.contains(f))
        return;
    m_folders << f;
    save();
    emit foldersChanged();
    scan(tr("Added %1").arg(tilde(f)));
}

void Library::removeFolder(int index)
{
    if (index < 0 || index >= m_folders.size())
        return;
    m_folders.removeAt(index);
    save();
    emit foldersChanged();
    scan();
}

void Library::rescan()
{
    if (!m_busy)
        scan(tr("Up to date"));
}

// Copies the new photos from a card or a phone's folder into the first folder, in
// year/month folders; the ones already in the library are skipped.
void Library::importFrom(const QUrl &folder)
{
    if (m_folders.isEmpty() || m_busy)
        return;
    const QString from = localPath(folder), to = m_folders.first();
    QMultiHash<qint64, QString> bySize;
    for (const Photo &p : std::as_const(m_photos))
        bySize.insert(p.size, p.path);
    setBusy(true, tr("Importing…"));
    QThread *t = QThread::create([this, from, to, bySize] {
        QStringList files;
        walk(from, files);
        int copied = 0, skipped = 0;
        for (const QString &src : std::as_const(files)) {
            if (m_quit)
                return;
            const qint64 size = QFileInfo(src).size();
            bool have = false;
            if (bySize.contains(size)) {
                const QByteArray h = fileHash(src);
                for (const QString &p : bySize.values(size))
                    if (fileHash(p) == h) {
                        have = true;
                        break;
                    }
            }
            if (have) {
                ++skipped;
                continue;
            }
            const Photo p = readPhoto(src, size, QFileInfo(src).lastModified().toSecsSinceEpoch());
            const QDate d = when(p.taken).date();
            const QString dir = to + QStringLiteral("/%1/%2").arg(d.year()).arg(d.month(), 2, 10, QLatin1Char('0'));
            QDir().mkpath(dir);
            const QString name = QFileInfo(src).fileName();
            QString dst = dir + QLatin1Char('/') + name;
            for (int k = 2; QFile::exists(dst); ++k)
                dst = dir + QStringLiteral("/%1 %2").arg(k).arg(name);
            if (QFile::copy(src, dst))
                ++copied;
        }
        QMetaObject::invokeMethod(this, [this, copied, skipped] {
            scan(tr("Imported %1; %2 already here").arg(photosWord(copied), thousands(skipped)));
        }, Qt::QueuedConnection);
    });
    m_workers << t;
    t->start();
}

QString Library::thumbsDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/thumbs");
}

QString Library::thumbsNote() const
{
    qint64 total = 0;
    int n = 0;
    QDirIterator it(thumbsDir(), QDir::Files);
    while (it.hasNext()) {
        total += it.nextFileInfo().size();
        ++n;
    }
    return tr("%1 thumbnails, %2. They're made again when needed.").arg(thousands(n), fileSize(total));
}

void Library::clearThumbs()
{
    QDir(thumbsDir()).removeRecursively();
    emit thumbsChanged();
    ++m_revision; // the grid asks for them again
    emit revisionChanged();
    emit toast(tr("Thumbnails cleared"));
}

void Library::addSamples()
{
    if (m_busy)
        return;
    const QString dir = m_dir + QStringLiteral("/Sample Photos");
    setBusy(true, tr("Making sample photos…"));
    QThread *t = QThread::create([this, dir] {
        const QStringList made = Sample::write(dir, 30, QDate::currentDate());
        QMetaObject::invokeMethod(this, [this, dir, made] {
            if (!m_folders.contains(dir))
                m_folders << dir;
            // A few favourites and an album, as a start.
            for (int i : {1, 4, 9})
                if (i < made.size())
                    m_favorites.insert(made.at(i));
            Album *trip = nullptr;
            for (Album &a : m_albums)
                if (a.name == tr("Autumn walks"))
                    trip = &a;
            if (!trip) {
                m_albums << Album{tr("Autumn walks"), {}};
                trip = &m_albums.last();
            }
            for (int i = 6; i < std::min<qsizetype>(12, made.size()); ++i)
                if (!trip->photos.contains(made.at(i)))
                    trip->photos << made.at(i);
            save();
            emit foldersChanged();
            scan(tr("Added %1 sample photos").arg(made.size()));
        }, Qt::QueuedConnection);
    });
    m_workers << t;
    t->start();
}

// ---- Duplicates: the same file, byte for byte, wherever it is ----

void Library::findDuplicates()
{
    if (m_dupsBusy)
        return;
    if (m_busy) { // the library is being read: look when it's done
        m_dupsAfterScan = true;
        m_dupsNote = tr("Looking…");
        emit dupsChanged();
        return;
    }
    m_dupsBusy = true;
    m_dupsNote = tr("Looking…");
    emit dupsChanged();
    QMultiHash<qint64, int> bySize;
    for (int i = 0; i < m_photos.size(); ++i)
        bySize.insert(m_photos.at(i).size, i);
    QList<QPair<int, QString>> candidates; // id, path
    for (qint64 size : bySize.uniqueKeys())
        if (bySize.count(size) > 1)
            for (int id : bySize.values(size))
                candidates << qMakePair(id, m_photos.at(id).path);
    QThread *t = QThread::create([this, candidates] {
        QHash<QByteArray, QList<QPair<int, QString>>> byHash;
        for (const auto &c : candidates) {
            if (m_quit)
                return;
            byHash[fileHash(c.second)] << c;
        }
        QList<QList<QPair<int, QString>>> groups;
        for (auto it = byHash.begin(); it != byHash.end(); ++it) {
            if (it.key().isEmpty() || it.value().size() < 2)
                continue;
            auto g = it.value();
            // The original: the shortest name ("IMG_1.jpg" before "IMG_1 (copy).jpg").
            std::sort(g.begin(), g.end(), [](const auto &a, const auto &b) {
                const int la = int(QFileInfo(a.second).fileName().size()), lb = int(QFileInfo(b.second).fileName().size());
                return la != lb ? la < lb : a.second < b.second;
            });
            groups << g;
        }
        std::sort(groups.begin(), groups.end(), [](const auto &a, const auto &b) { return a.first().second < b.first().second; });
        QMetaObject::invokeMethod(this, [this, groups] {
            m_dups.clear();
            int copies = 0;
            for (int g = 0; g < groups.size(); ++g)
                for (int k = 0; k < groups.at(g).size(); ++k) {
                    const int id = groups.at(g).at(k).first;
                    m_dups << QVariantMap{{QStringLiteral("id"), id}, {QStringLiteral("group"), g},
                                          {QStringLiteral("original"), k == 0}, {QStringLiteral("keep"), k == 0},
                                          {QStringLiteral("file"), tilde(groups.at(g).at(k).second)},
                                          {QStringLiteral("size"), fileSize(m_photos.at(id).size)}};
                    copies += k > 0;
                }
            m_dupsBusy = false;
            m_dupsNote = groups.isEmpty() ? tr("No copies: every photo is there once.")
                                          : (copies == 1 ? tr("1 copy of %1. Tick the ones to keep.").arg(photosWord(groups.size()))
                                                             : tr("%1 copies of %2. Tick the ones to keep.").arg(thousands(copies), photosWord(groups.size())));
            emit dupsChanged();
        }, Qt::QueuedConnection);
    });
    m_workers << t;
    t->start();
}

void Library::setKeep(int row, bool keep)
{
    if (row < 0 || row >= m_dups.size())
        return;
    QVariantMap m = m_dups.at(row).toMap();
    m.insert(QStringLiteral("keep"), keep);
    m_dups[row] = m;
    emit dupsChanged();
}

int Library::trashDuplicates()
{
    QVariantList ids;
    for (const QVariant &v : std::as_const(m_dups))
        if (!v.toMap().value(QStringLiteral("keep")).toBool())
            ids << v.toMap().value(QStringLiteral("id"));
    m_dups.clear();
    const int n = trash(ids);
    m_dupsNote = tr("%1 moved to the trash.").arg(photosWord(n));
    emit dupsChanged();
    return n;
}

// ---- Elsewhere ----

void Library::openExternal(int id) const
{
    QDesktopServices::openUrl(url(id));
}

bool Library::canReveal() const
{
#ifdef Q_OS_ANDROID
    return false; // no file manager to show a folder in
#else
    return true;
#endif
}

void Library::reveal(int id) const
{
    if (id >= 0 && id < m_photos.size())
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_photos.at(id).path).path()));
}

void Library::openMap(int id) const
{
    if (id < 0 || id >= m_photos.size() || !m_photos.at(id).hasGps)
        return;
    const Photo &p = m_photos.at(id);
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://www.openstreetmap.org/?mlat=%1&mlon=%2#map=14/%1/%2")
                                       .arg(p.lat, 0, 'f', 5).arg(p.lon, 0, 'f', 5)));
}
