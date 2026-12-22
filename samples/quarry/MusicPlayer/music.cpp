#include "music.h"

#include "sample.h"
#include "tags.h"

#include <QCache>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMutex>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThread>

#include <algorithm>

namespace {

// "28 s", "3 min", "1 h 5 min": an album's or show's length.
QString longText(double seconds)
{
    const qint64 s = qRound64(seconds);
    if (s < 60) return QObject::tr("%1 s").arg(s);
    if (s < 3600) return QObject::tr("%1 min").arg((s + 30) / 60);
    return QObject::tr("%1 h %2 min").arg(s / 3600).arg(s / 60 % 60);
}

QString fileUrl(const QString &path)
{
    if (path.isEmpty()) return {};
    return path.startsWith(QLatin1String("content:")) ? path : QUrl::fromLocalFile(path).toString();
}

QUrl mediaUrl(const QString &path)
{
    return path.startsWith(QLatin1String("content:")) ? QUrl(path) : QUrl::fromLocalFile(path);
}

const QByteArray kAgent = "Music Player (Qt sample)";

// "1 song", "3 songs" (English without translation files).
QString count(qsizetype n, const char *one, const char *many)
{
    return QStringLiteral("%1 %2").arg(n).arg(QLatin1String(n == 1 ? one : many));
}

} // namespace

// --- Covers ---

QImage CoverProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    // A few hundred decoded covers at most; a list scrolls back to the same ones.
    static QCache<QString, QImage> cache(64 * 1024); // in KB
    static QMutex lock;
    const QString key = id + QStringLiteral("@%1x%2").arg(requestedSize.width()).arg(requestedSize.height());
    {
        QMutexLocker l(&lock);
        if (const QImage *hit = cache.object(key)) {
            *size = hit->size();
            return *hit;
        }
    }
    const QString path = QUrl::fromPercentEncoding(id.toUtf8());
    Tags::Info info;
    QImage img;
    if (Tags::read(path, &info, true) && !info.cover.isEmpty()) img = QImage::fromData(info.cover);
    if (img.isNull()) {
        img = QImage(1, 1, QImage::Format_ARGB32);
        img.fill(Qt::transparent);
    } else if (requestedSize.isValid() && (img.width() > requestedSize.width() || img.height() > requestedSize.height())) {
        img = img.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    *size = img.size();
    QMutexLocker l(&lock);
    cache.insert(key, new QImage(img), int(img.sizeInBytes() / 1024) + 1);
    return img;
}

// --- Music ---

Music::Music(QObject *parent) : QObject(parent), m_nam(new QNetworkAccessManager(this))
{
    m_data = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(m_data);
    m_player.setAudioOutput(&m_output);

    // The settings, and where it was left.
    const bool firstRun = !QFile::exists(dataPath("settings.json"));
    QFile f(dataPath("settings.json"));
    QJsonObject s;
    if (f.open(QIODevice::ReadOnly)) s = QJsonDocument::fromJson(f.readAll()).object();
    m_musicDir = s["music_dir"].toString();
    m_output.setVolume(s["volume"].toDouble(0.8));
    m_shuffle = s["shuffle"].toBool();
    m_repeat = s["repeat"].toInt();
    for (const QJsonValue v : s["queue"].toArray()) {
        const QJsonObject o = v.toObject();
        m_queue.append({o["path"].toString(), o["feed"].toString(), o["guid"].toString()});
    }
    m_unshuffled = m_queue;
    m_at = std::clamp(s["at"].toInt(), 0, int(std::max<qsizetype>(0, m_queue.size() - 1)));
    const double lastPosition = s["position"].toDouble();

    m_tracks = Library::loadCache(dataPath("library.json"));
    m_albums = Library::albums(m_tracks);
    m_shows = Podcasts::load(dataPath("podcasts.json"));

    connect(&m_player, &QMediaPlayer::playbackStateChanged, this, &Music::playingChanged);
    connect(&m_player, &QMediaPlayer::positionChanged, this, &Music::progressChanged);
    connect(&m_player, &QMediaPlayer::durationChanged, this, &Music::progressChanged);
    connect(&m_output, &QAudioOutput::volumeChanged, this, &Music::volumeChanged);
    connect(&m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if ((status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) && m_pendingSeek >= 0 && playing()) {
            m_player.setPosition(m_pendingSeek);
            m_pendingSeek = -1;
        } else if (status == QMediaPlayer::EndOfMedia) {
            ended();
        }
    });
    connect(&m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &e) {
        showToast(tr("Couldn't play it: %1").arg(e));
    });

    // Every second: the sleep timer; every ten while playing, where it got to.
    m_tick.setInterval(1000);
    int ticks = 0;
    connect(&m_tick, &QTimer::timeout, this, [this, ticks]() mutable {
        if (m_sleepAt.isValid() && QDateTime::currentDateTime() >= m_sleepAt) {
            m_sleepAt = QDateTime();
            m_player.pause();
            keepPlace();
            saveShows();
            showToast(tr("Good night"));
            emit sleepChanged();
        } else if (m_sleepAt.isValid()) {
            emit sleepChanged();
        }
        if (playing() && ++ticks % 10 == 0) {
            keepPlace();
            saveSettings();
            if (m_at < m_queue.size() && m_queue[m_at].isEpisode()) saveShows();
        }
    });
    m_tick.start();
    // Android's media backend doesn't report its position as it goes: ask four times a
    // second while playing.
    m_poll.setInterval(250);
    connect(&m_poll, &QTimer::timeout, this, &Music::progressChanged);
    connect(&m_player, &QMediaPlayer::playbackStateChanged, this, [this] {
        // A place to start from, kept until it plays (Android ignores seeks before then).
        if (playing() && m_pendingSeek >= 0 && m_player.mediaStatus() != QMediaPlayer::LoadingMedia) {
            m_player.setPosition(m_pendingSeek);
            m_pendingSeek = -1;
        }
        if (playing()) m_poll.start(); else m_poll.stop();
        emit progressChanged();
    });

    if (firstRun) {
        loadSample();
    } else {
        scan(); // what changed since: in the background, from the cache
    }
    if (!m_queue.isEmpty()) {
        load(m_at, false, lastPosition);
    }
}

Music::~Music()
{
    keepPlace();
    saveSettings();
    saveShows();
}

void Music::showToast(const QString &text)
{
    m_toast = text;
    emit toastChanged();
    QTimer::singleShot(3000, this, [this, text] {
        if (m_toast == text) { m_toast.clear(); emit toastChanged(); }
    });
}

void Music::saveSettings() const
{
    QJsonArray q;
    for (const Item &i : m_queue)
        q.append(i.isEpisode() ? QJsonObject{{"feed", i.feed}, {"guid", i.guid}} : QJsonObject{{"path", i.path}});
    const QJsonObject s{{"music_dir", m_musicDir}, {"volume", m_output.volume()}, {"shuffle", m_shuffle}, {"repeat", m_repeat},
                        {"queue", q}, {"at", m_at}, {"position", position()}};
    QSaveFile f(dataPath("settings.json"));
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(s).toJson());
        f.commit();
    }
}

void Music::saveShows() const { Podcasts::save(dataPath("podcasts.json"), m_shows); }

QString Music::musicFolder() const { return m_musicDir.isEmpty() ? dataPath("Sample Music") : m_musicDir; }

QString Music::musicDir() const
{
    const QString d = musicFolder();
    if (d.startsWith(QLatin1String("content:"))) return QUrl::fromPercentEncoding(d.section('/', -1).toUtf8()).section(':', -1);
    const QString home = QDir::homePath();
    if (d.startsWith(m_data)) return tr("The sample music, in the app's folder");
    return d.startsWith(home + '/') ? QStringLiteral("~") + d.mid(home.size()) : d;
}

QString Music::libraryNote() const
{
    if (m_scanning) return m_scanTotal ? tr("Looking through it… %1 of %2").arg(m_scanDone).arg(m_scanTotal) : tr("Looking through it…");
    return count(m_tracks.size(), "song", "songs") + tr(" in ") + count(m_albums.size(), "album", "albums");
}

// --- Pictures ---

QString Music::albumCover(const Album &a) const
{
    for (int t : a.tracks)
        if (m_tracks[t].embeddedCover) return QStringLiteral("image://cover/") + QString::fromUtf8(QUrl::toPercentEncoding(m_tracks[t].path));
    return a.tracks.isEmpty() ? QString() : fileUrl(Library::coverFile(m_tracks[a.tracks.first()].path));
}

QString Music::showCover(const Show &s) const
{
    if (!s.imageFile.isEmpty() && QFileInfo::exists(s.imageFile)) return fileUrl(s.imageFile);
    if (s.imageUrl.startsWith(QLatin1String("file:"))) return s.imageUrl;
    return {};
}

int Music::albumOf(int track) const
{
    for (int i = 0; i < m_albums.size(); ++i)
        if (m_albums[i].tracks.contains(track)) return i;
    return -1;
}

QPair<int, int> Music::findEpisode(const QString &feed, const QString &guid) const
{
    for (int s = 0; s < m_shows.size(); ++s) {
        if (m_shows[s].feed != feed) continue;
        for (int e = 0; e < m_shows[s].episodes.size(); ++e)
            if (m_shows[s].episodes[e].guid == guid) return {s, e};
    }
    return {-1, -1};
}

// --- The library ---

QVariantList Music::albums() const
{
    QVariantList out;
    for (int i = 0; i < m_albums.size(); ++i) {
        const Album &a = m_albums[i];
        out.append(QVariantMap{{"index", i}, {"title", a.title}, {"artist", a.artist}, {"cover", albumCover(a)},
                               {"tint", Library::tint(a.key)}, {"letters", Library::letters(a.title)},
                               {"meta", (a.year ? QString::number(a.year) + QStringLiteral(" · ") : QString()) + count(a.tracks.size(), "song", "songs")}});
    }
    return out;
}

QVariantMap Music::trackItem(int t, const QString &number) const
{
    const Track &tr_ = m_tracks[t];
    const int a = albumOf(t);
    const Item current = m_at < m_queue.size() ? m_queue[m_at] : Item();
    return {{"id", t}, {"title", tr_.title}, {"artist", tr_.artist}, {"album", tr_.album}, {"number", number},
            {"length", clock(tr_.seconds)}, {"playing", !current.isEpisode() && current.path == tr_.path},
            {"cover", a >= 0 ? albumCover(m_albums[a]) : QString()}, {"tint", a >= 0 ? Library::tint(m_albums[a].key) : QString()},
            {"letters", Library::letters(tr_.album)}};
}

QList<int> Music::shownSongs() const
{
    QList<int> out;
    const QString q = m_search.trimmed().toLower();
    for (int i = 0; i < m_tracks.size(); ++i) {
        const Track &t = m_tracks[i];
        if (q.isEmpty() || t.title.toLower().contains(q) || t.artist.toLower().contains(q) || t.album.toLower().contains(q)) out.append(i);
    }
    std::sort(out.begin(), out.end(), [this](int a, int b) { return m_tracks[a].title.toLower() < m_tracks[b].title.toLower(); });
    return out;
}

QVariantList Music::songs() const
{
    QVariantList out;
    for (int t : shownSongs()) out.append(trackItem(t, QString()));
    return out;
}

void Music::setSearch(const QString &s)
{
    if (s == m_search) return;
    m_search = s;
    emit libraryChanged();
}

void Music::setOpenAlbum(int i)
{
    m_openAlbum = i >= 0 && i < m_albums.size() ? i : -1;
    emit libraryChanged();
}

QVariantMap Music::album() const
{
    if (m_openAlbum < 0) return {};
    const Album &a = m_albums[m_openAlbum];
    QVariantList tracks;
    int n = 0;
    for (int t : a.tracks) tracks.append(trackItem(t, QString::number(m_tracks[t].track ? m_tracks[t].track : ++n)));
    QStringList meta;
    if (a.year) meta << QString::number(a.year);
    meta << count(a.tracks.size(), "song", "songs") << longText(a.seconds);
    return {{"title", a.title}, {"artist", a.artist}, {"meta", meta.join(QStringLiteral(" · "))}, {"cover", albumCover(a)},
            {"tint", Library::tint(a.key)}, {"letters", Library::letters(a.title)}, {"tracks", tracks}};
}

void Music::scan()
{
    if (m_scanning) return;
    m_scanning = true;
    m_scanDone = m_scanTotal = 0;
    emit libraryChanged();
    const QString dir = musicFolder();
    const QList<Track> cache = m_tracks;
    QThread *t = QThread::create([this, dir, cache] {
        const QList<Track> tracks = Library::scan(dir, cache, [this](int done, int total) {
            QMetaObject::invokeMethod(this, [this, done, total] { m_scanDone = done; m_scanTotal = total; emit libraryChanged(); });
        });
        QMetaObject::invokeMethod(this, [this, tracks] {
            m_scanning = false;
            m_tracks = tracks;
            m_albums = Library::albums(m_tracks);
            if (m_openAlbum >= m_albums.size()) m_openAlbum = -1;
            Library::saveCache(dataPath("library.json"), m_tracks);
            emit libraryChanged();
            emit nowChanged();
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}

void Music::rescan() { scan(); }

void Music::chooseMusic(const QUrl &folder)
{
    if (folder.isEmpty()) return;
    m_musicDir = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    saveSettings();
    m_tracks.clear();
    m_albums.clear();
    m_openAlbum = -1;
    emit libraryChanged();
    scan();
}

void Music::useSamples()
{
    m_musicDir.clear();
    saveSettings();
    m_tracks.clear();
    m_albums.clear();
    m_openAlbum = -1;
    emit libraryChanged();
    loadSample();
}

void Music::loadSample()
{
    if (!Sample::writeMusic(dataPath("Sample Music"))) {
        showToast(tr("Couldn't write the samples"));
        return;
    }
    if (!m_musicDir.isEmpty()) showToast(tr("The sample songs are in the app's folder: Settings › Use the samples to hear them"));
    const QString feed = Sample::writePodcast(dataPath("Sample Podcast"), QDate::currentDate());
    if (!feed.isEmpty()) fetch(feed, !std::any_of(m_shows.begin(), m_shows.end(), [&](const Show &s) { return s.feed == feed; }));
    scan();
}

// --- Podcasts ---

QVariantList Music::shows() const
{
    QVariantList out;
    for (int i = 0; i < m_shows.size(); ++i) {
        const Show &s = m_shows[i];
        const int left = s.left();
        out.append(QVariantMap{{"index", i}, {"title", s.title}, {"artist", s.author}, {"cover", showCover(s)},
                               {"tint", Library::tint(s.feed)}, {"letters", Library::letters(s.title)},
                               {"meta", left ? tr("%1 new").arg(left) : tr("All heard")}});
    }
    return out;
}

void Music::setOpenShow(int i)
{
    m_openShow = i >= 0 && i < m_shows.size() ? i : -1;
    m_deleteArmed = false;
    emit showsChanged();
}

QVariantMap Music::show() const
{
    if (m_openShow < 0) return {};
    const Show &s = m_shows[m_openShow];
    const Item current = m_at < m_queue.size() ? m_queue[m_at] : Item();
    QVariantList eps;
    const QLocale en(QLocale::English);
    for (int i = 0; i < s.episodes.size(); ++i) {
        const Episode &e = s.episodes[i];
        QStringList meta;
        if (e.published) meta << en.toString(QDateTime::fromSecsSinceEpoch(e.published).date(), QStringLiteral("MMM d")).toUpper();
        if (e.seconds > 0) meta << longText(e.seconds).toUpper();
        const bool downloaded = !e.file.isEmpty() && QFileInfo::exists(e.file);
        eps.append(QVariantMap{{"index", i}, {"title", e.title}, {"summary", e.summary}, {"meta", meta.join(QStringLiteral(" · "))},
                               // 0 not downloaded, 1 downloading, 2 downloaded
                               {"state", m_downloads.contains(e.guid) ? 1 : downloaded ? 2 : 0},
                               {"progress", m_downloads.value(e.guid)}, {"played", e.played},
                               {"heard", e.seconds > 0 ? std::min(1.0, e.position / e.seconds) : 0.0},
                               {"playing", current.feed == s.feed && current.guid == e.guid}});
    }
    return {{"title", s.title}, {"author", s.author}, {"description", s.description}, {"cover", showCover(s)},
            {"tint", Library::tint(s.feed)}, {"letters", Library::letters(s.title)}, {"episodes", eps}};
}

QString Music::downloadsNote() const
{
    int n = 0;
    qint64 bytes = 0;
    for (const Show &s : m_shows)
        for (const Episode &e : s.episodes)
            if (!e.file.isEmpty() && QFileInfo::exists(e.file)) { ++n; bytes += QFileInfo(e.file).size(); }
    if (!n) return tr("No episodes downloaded.");
    return count(n, "episode", "episodes") + tr(" downloaded") + QStringLiteral(" · %1 MB").arg((bytes + 500'000) / 1'000'000);
}

void Music::fetch(const QString &feed, bool isNew)
{
    auto done = [this, feed, isNew](const QByteArray &xml, const QString &failure) {
        --m_fetching;
        QString error = failure;
        Show fresh;
        if (error.isEmpty()) fresh = Podcasts::parse(feed, xml, &error);
        if (!error.isEmpty()) {
            showToast(error);
            emit showsChanged();
            return;
        }
        int at = -1;
        for (int i = 0; i < m_shows.size(); ++i)
            if (m_shows[i].feed == feed) at = i;
        if (at >= 0) {
            m_shows[at] = Podcasts::merge(m_shows[at], fresh);
        } else {
            m_shows.append(fresh);
            at = int(m_shows.size() - 1);
            if (isNew && !feed.startsWith(m_data)) showToast(tr("Following %1").arg(fresh.title));
        }
        saveShows();
        fetchArt(at);
        emit showsChanged();
    };
    ++m_fetching;
    emit showsChanged();
    const QString local = Podcasts::localPath(feed);
    if (!local.isEmpty()) {
        QFile f(local);
        if (f.open(QIODevice::ReadOnly)) done(f.readAll(), {});
        else done({}, tr("Couldn't read %1").arg(local));
        return;
    }
    QNetworkRequest req{QUrl(feed)};
    req.setHeader(QNetworkRequest::UserAgentHeader, kAgent);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *r = m_nam->get(req);
    connect(r, &QNetworkReply::finished, this, [r, done] {
        r->deleteLater();
        if (r->error() != QNetworkReply::NoError) done({}, QObject::tr("Couldn't reach the feed: %1").arg(r->errorString()));
        else done(r->readAll(), {});
    });
}

void Music::fetchArt(int at)
{
    const Show &s = m_shows[at];
    if (s.imageUrl.isEmpty() || s.imageUrl.startsWith(QLatin1String("file:")) || (!s.imageFile.isEmpty() && QFileInfo::exists(s.imageFile)))
        return;
    QNetworkRequest req{QUrl(s.imageUrl)};
    req.setHeader(QNetworkRequest::UserAgentHeader, kAgent);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *r = m_nam->get(req);
    const QString feed = s.feed;
    connect(r, &QNetworkReply::finished, this, [this, r, feed] {
        r->deleteLater();
        const QImage img = QImage::fromData(r->readAll());
        if (img.isNull()) return;
        QDir().mkpath(dataPath("Art"));
        const QString file = dataPath("Art/") + Podcasts::fileKey(feed) + QStringLiteral(".png");
        // Kept small: it's shown at most a few hundred pixels across.
        if (!img.scaled(600, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(file)) return;
        for (Show &sh : m_shows)
            if (sh.feed == feed) sh.imageFile = file;
        saveShows();
        emit showsChanged();
    });
}

void Music::addFeed(const QString &addressIn)
{
    const QString address = addressIn.trimmed();
    if (address.isEmpty()) return;
    for (int i = 0; i < m_shows.size(); ++i)
        if (m_shows[i].feed == address) { setOpenShow(i); return; }
    fetch(address, true);
}

void Music::refreshFeeds()
{
    for (const Show &s : std::as_const(m_shows)) fetch(s.feed, false);
}

void Music::unsubscribe()
{
    if (m_openShow < 0) return;
    const Show s = m_shows.takeAt(m_openShow);
    for (const Episode &e : s.episodes)
        if (!e.file.isEmpty()) QFile::remove(e.file);
    if (m_at < m_queue.size() && m_queue[m_at].feed == s.feed) {
        m_player.stop();
        m_player.setSource({});
        m_queue.clear();
        m_at = 0;
        emit nowChanged();
    }
    m_openShow = -1;
    saveShows();
    saveSettings();
    showToast(tr("Unfollowed %1").arg(s.title));
    emit showsChanged();
}

void Music::downloadEpisode(int index)
{
    if (m_openShow < 0 || index < 0 || index >= m_shows[m_openShow].episodes.size()) return;
    const Show &s = m_shows[m_openShow];
    const Episode &e = s.episodes[index];
    if (m_downloads.contains(e.guid)) return;
    QDir().mkpath(dataPath("Episodes"));
    const QString to = dataPath("Episodes/") + Podcasts::fileKey(e.url) + QLatin1Char('.') + Podcasts::extension(e.url);
    const QString feed = s.feed, guid = e.guid;
    auto finish = [this, feed, guid, to](const QString &error) {
        m_downloads.remove(guid);
        const auto [si, ei] = findEpisode(feed, guid);
        if (!error.isEmpty()) {
            showToast(error);
        } else if (si >= 0) {
            m_shows[si].episodes[ei].file = to;
            saveShows();
            if (m_playWhenReady == guid) {
                m_playWhenReady.clear();
                m_queue = m_unshuffled = {Item{QString(), feed, guid}};
                load(0, true);
            }
        }
        emit showsChanged();
    };
    const QString local = Podcasts::localPath(e.url);
    if (!local.isEmpty()) {
        QFile::remove(to);
        finish(QFile::copy(local, to) ? QString() : tr("Couldn't copy %1").arg(local));
        return;
    }
    m_downloads.insert(guid, 0);
    emit showsChanged();
    auto *file = new QFile(to + QStringLiteral(".part"), this);
    if (!file->open(QIODevice::WriteOnly)) {
        delete file;
        finish(tr("Couldn't write the episode"));
        return;
    }
    QNetworkRequest req{QUrl(e.url)};
    req.setHeader(QNetworkRequest::UserAgentHeader, kAgent);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *r = m_nam->get(req);
    connect(r, &QNetworkReply::readyRead, this, [r, file] { file->write(r->readAll()); });
    connect(r, &QNetworkReply::downloadProgress, this, [this, guid](qint64 got, qint64 total) {
        if (total > 0 && got * 100 / total != qint64(m_downloads.value(guid) * 100)) {
            m_downloads[guid] = double(got) / total;
            emit showsChanged();
        }
    });
    connect(r, &QNetworkReply::finished, this, [r, file, to, finish] {
        r->deleteLater();
        file->write(r->readAll());
        file->close();
        file->deleteLater();
        if (r->error() != QNetworkReply::NoError) {
            file->remove();
            finish(QObject::tr("Couldn't download it: %1").arg(r->errorString()));
            return;
        }
        QFile::remove(to);
        file->rename(to);
        finish({});
    });
}

void Music::playEpisode(int index)
{
    if (m_openShow < 0 || index < 0 || index >= m_shows[m_openShow].episodes.size()) return;
    const Show &s = m_shows[m_openShow];
    const Episode &e = s.episodes[index];
    const Item item{QString(), s.feed, e.guid};
    if (m_at < m_queue.size() && m_queue[m_at] == item) { togglePlay(); return; }
    if (!e.file.isEmpty() && QFileInfo::exists(e.file)) {
        keepPlace();
        m_queue = m_unshuffled = {item};
        load(0, true);
        return;
    }
    // Press play on one that isn't here yet: it downloads first.
    m_playWhenReady = e.guid;
    showToast(tr("Downloading it first…"));
    downloadEpisode(index);
}

void Music::markEpisode(int index)
{
    if (m_openShow < 0 || index < 0 || index >= m_shows[m_openShow].episodes.size()) return;
    Episode &e = m_shows[m_openShow].episodes[index];
    e.played = !e.played;
    e.position = 0;
    saveShows();
    emit showsChanged();
}

void Music::deleteDownloads()
{
    if (!m_deleteArmed) { // asks once: press again to delete
        m_deleteArmed = true;
        emit showsChanged();
        QTimer::singleShot(4000, this, [this] { m_deleteArmed = false; emit showsChanged(); });
        return;
    }
    m_deleteArmed = false;
    if (m_at < m_queue.size() && m_queue[m_at].isEpisode()) {
        keepPlace();
        m_player.stop();
        m_player.setSource({});
        m_queue.clear();
        m_at = 0;
        emit nowChanged();
    }
    for (Show &s : m_shows)
        for (Episode &e : s.episodes) e.file.clear();
    QDir(dataPath("Episodes")).removeRecursively();
    saveShows();
    saveSettings();
    showToast(tr("Downloads deleted"));
    emit showsChanged();
}

// --- Playing ---

QVariantMap Music::itemView(const Item &item) const
{
    if (item.isEpisode()) {
        const auto [s, e] = findEpisode(item.feed, item.guid);
        if (s < 0) return {};
        const Show &show = m_shows[s];
        return {{"title", show.episodes[e].title}, {"subtitle", show.title}, {"cover", showCover(show)},
                {"tint", Library::tint(show.feed)}, {"letters", Library::letters(show.title)},
                {"length", clock(show.episodes[e].seconds)}, {"seconds", show.episodes[e].seconds}, {"episode", true}};
    }
    for (int t = 0; t < m_tracks.size(); ++t) {
        if (m_tracks[t].path != item.path) continue;
        const int a = albumOf(t);
        return {{"title", m_tracks[t].title}, {"subtitle", m_tracks[t].artist + QStringLiteral(" · ") + m_tracks[t].album},
                {"cover", a >= 0 ? albumCover(m_albums[a]) : QString()}, {"tint", a >= 0 ? Library::tint(m_albums[a].key) : QString()},
                {"letters", Library::letters(m_tracks[t].album)}, {"length", clock(m_tracks[t].seconds)}, {"seconds", m_tracks[t].seconds}, {"episode", false}};
    }
    return {{"title", QFileInfo(item.path).completeBaseName()}, {"subtitle", QString()}, {"letters", QStringLiteral("♪")},
            {"tint", Library::tint(item.path)}, {"episode", false}};
}

QVariantMap Music::now() const
{
    if (m_at >= m_queue.size()) return {};
    return itemView(m_queue[m_at]);
}

QVariantList Music::upNext() const
{
    QVariantList out;
    for (qsizetype i = m_at + 1; i < m_queue.size() && out.size() < 100; ++i) out.append(itemView(m_queue[i]));
    return out;
}

double Music::duration() const
{
    if (m_player.duration() > 0) return m_player.duration() / 1000.0;
    // Before it has loaded: what the tags or the feed said.
    return m_knownLength;
}

QString Music::clock(double seconds) const
{
    const qint64 s = std::max<qint64>(0, qint64(seconds));
    return s >= 3600 ? QStringLiteral("%1:%2:%3").arg(s / 3600).arg(s / 60 % 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0'))
                     : QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
}

void Music::setVolume(double v) { m_output.setVolume(std::clamp(v, 0.0, 1.0)); }

// Remembers where the episode that's playing got to.
void Music::keepPlace(bool finished)
{
    if (m_at >= m_queue.size() || !m_queue[m_at].isEpisode()) return;
    const auto [s, e] = findEpisode(m_queue[m_at].feed, m_queue[m_at].guid);
    if (s < 0) return;
    Episode &ep = m_shows[s].episodes[e];
    const double pos = position();
    if (finished) { ep.played = true; ep.position = 0; }
    else if (pos > 1) ep.position = pos;
}

bool Music::load(int at, bool play, double start)
{
    if (at < 0 || at >= m_queue.size()) return false;
    const Item item = m_queue[at];
    QString path = item.path;
    if (item.isEpisode()) {
        const auto [s, e] = findEpisode(item.feed, item.guid);
        path = s >= 0 ? m_shows[s].episodes[e].file : QString();
        if (start <= 0 && s >= 0) start = m_shows[s].episodes[e].position;
    }
    if (path.isEmpty() || (!path.startsWith(QLatin1String("content:")) && !QFileInfo::exists(path))) {
        showToast(tr("That file isn't there any more"));
        return false;
    }
    m_at = at;
    m_knownLength = itemView(item).value("seconds").toDouble();
    m_pendingSeek = start > 1 ? qint64((item.isEpisode() ? std::max(0.0, start - 2) : start) * 1000) : -1;
    m_player.setSource(mediaUrl(path));
    if (play) m_player.play();
    saveSettings();
    saveShows();
    emit nowChanged();
    emit libraryChanged(); // the playing marks
    emit showsChanged();
    return true;
}

void Music::playList(const QList<Item> &items, int start, bool shuffled)
{
    if (items.isEmpty()) return;
    keepPlace();
    m_unshuffled = items;
    m_shuffle = shuffled;
    QList<Item> q = items;
    if (shuffled) {
        const Item first = q.takeAt(std::clamp(start, 0, int(q.size() - 1)));
        std::shuffle(q.begin(), q.end(), *QRandomGenerator::global());
        if (start > 0) q.prepend(first); // the one chosen first, then the rest in any order
        else { q.append(first); std::shuffle(q.begin(), q.end(), *QRandomGenerator::global()); }
        m_queue = q;
        load(0, true);
    } else {
        m_queue = q;
        load(start, true);
    }
}

void Music::playAlbum(bool shuffled)
{
    if (m_openAlbum < 0) return;
    QList<Item> items;
    for (int t : m_albums[m_openAlbum].tracks) items.append({m_tracks[t].path, {}, {}});
    playList(items, 0, shuffled);
}

void Music::playAlbumTrack(int position)
{
    if (m_openAlbum < 0) return;
    QList<Item> items;
    for (int t : m_albums[m_openAlbum].tracks) items.append({m_tracks[t].path, {}, {}});
    if (position >= 0 && position < items.size() && m_at < m_queue.size() && m_queue[m_at] == items[position]) { togglePlay(); return; }
    playList(items, position, m_shuffle);
}

void Music::playSong(int position)
{
    const QList<int> shown = shownSongs();
    if (position < 0 || position >= shown.size()) return;
    QList<Item> items;
    for (int t : shown) items.append({m_tracks[t].path, {}, {}});
    if (m_at < m_queue.size() && m_queue[m_at] == items[position]) { togglePlay(); return; }
    playList(items, position, m_shuffle);
}

void Music::advance(bool byUser)
{
    if (!byUser && m_repeat == 2) { load(m_at, true); return; }
    if (m_at + 1 < m_queue.size()) load(m_at + 1, true);
    else if (m_repeat == 1 && !m_queue.isEmpty() && !m_queue[0].isEpisode()) load(0, true);
    else load(m_at, false); // the end: stay on the last one, stopped at its start
}

// The one playing came to its end.
void Music::ended()
{
    keepPlace(true);
    if (m_sleepAtEnd) {
        m_sleepAtEnd = false;
        saveShows();
        load(m_at, false);
        emit sleepChanged();
        showToast(tr("Good night"));
    } else if (m_at < m_queue.size() && m_queue[m_at].isEpisode()) {
        saveShows();
        load(m_at, false);
    } else {
        advance(false);
    }
}

void Music::togglePlay()
{
    if (m_queue.isEmpty()) {
        // Nothing chosen yet: the first album.
        if (!m_albums.isEmpty()) { m_openAlbum = m_openAlbum < 0 ? 0 : m_openAlbum; playAlbum(false); }
        return;
    }
    if (m_player.source().isEmpty()) { load(m_at, true); return; }
    if (playing()) {
        m_player.pause();
        keepPlace();
        saveSettings();
        saveShows();
    } else {
        m_player.play();
    }
}

void Music::next()
{
    if (m_at < m_queue.size() && m_queue[m_at].isEpisode()) { skip(30); return; }
    advance(true);
}

void Music::previous()
{
    if (m_at < m_queue.size() && m_queue[m_at].isEpisode()) { skip(-15); return; }
    // Back to its start, unless it has only just started.
    if (m_player.position() > 3000 || m_at == 0) m_player.setPosition(0);
    else load(m_at - 1, playing());
}

void Music::seek(double fraction)
{
    const qint64 to = qint64(std::clamp(fraction, 0.0, 1.0) * duration() * 1000);
    if (playing()) {
        m_pendingSeek = -1;
        m_player.setPosition(to);
    } else {
        m_pendingSeek = to; // taken when it plays
        emit progressChanged();
    }
}

void Music::skip(int seconds)
{
    seek(duration() > 0 ? (position() + seconds) / duration() : 0);
}

void Music::toggleShuffle()
{
    m_shuffle = !m_shuffle;
    if (m_queue.size() > 1 && m_at < m_queue.size()) {
        const Item current = m_queue[m_at];
        if (m_shuffle) {
            // The one playing stays first; the rest in any order.
            m_unshuffled = m_queue;
            QList<Item> rest = m_queue;
            rest.removeAt(m_at);
            std::shuffle(rest.begin(), rest.end(), *QRandomGenerator::global());
            rest.prepend(current);
            m_queue = rest;
            m_at = 0;
        } else if (!m_unshuffled.isEmpty()) {
            m_queue = m_unshuffled;
            m_at = std::max(0, int(m_queue.indexOf(current)));
        }
    }
    saveSettings();
    showToast(m_shuffle ? tr("Shuffle on") : tr("Shuffle off"));
    emit nowChanged();
}

void Music::cycleRepeat()
{
    m_repeat = (m_repeat + 1) % 3;
    saveSettings();
    showToast(m_repeat == 0 ? tr("Repeat off") : m_repeat == 1 ? tr("Repeat the list") : tr("Repeat this one"));
    emit nowChanged();
}

void Music::playQueueAt(int offset)
{
    load(m_at + 1 + offset, true);
}

QString Music::sleepNote() const
{
    if (m_sleepAtEnd) return tr("At the end of this one");
    if (!m_sleepAt.isValid()) return {};
    const qint64 left = QDateTime::currentDateTime().secsTo(m_sleepAt);
    return tr("In %1").arg(clock(double(left)));
}

void Music::sleep()
{
    // Off, 15, 30, 60 minutes, the end of this one, off.
    const auto mins = [](int m) { return QDateTime::currentDateTime().addSecs(m * 60); };
    QString note;
    if (m_sleepAtEnd) {
        m_sleepAtEnd = false;
        note = tr("Sleep timer off");
    } else if (!m_sleepAt.isValid()) {
        m_sleepAt = mins(15);
        note = tr("Sleep in 15 minutes");
    } else {
        const qint64 left = QDateTime::currentDateTime().secsTo(m_sleepAt);
        if (left > 45 * 60) { m_sleepAt = QDateTime(); m_sleepAtEnd = true; note = tr("Sleep at the end of this one"); }
        else if (left > 20 * 60) { m_sleepAt = mins(60); note = tr("Sleep in an hour"); }
        else { m_sleepAt = mins(30); note = tr("Sleep in 30 minutes"); }
    }
    showToast(note);
    emit sleepChanged();
}
