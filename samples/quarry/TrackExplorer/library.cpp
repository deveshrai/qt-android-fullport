#include "library.h"

#include "tiles.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

static const double kMile = 1609.344;

static QString fileArg(const QUrl &url) { return url.isLocalFile() ? url.toLocalFile() : url.toString(); } // content: URIs

Library::Library(QObject *parent)
    : QObject(parent)
{
    QSettings s;
    m_miles = s.value(QStringLiteral("miles"), false).toBool();
    m_maxHr = s.value(QStringLiteral("maxHr"), 190).toInt();
    m_tiles = s.value(QStringLiteral("tiles"), true).toBool();
    Tiles::instance()->setOffline(!m_tiles);
    QDir().mkpath(dir());
    QFile index(dir() + QStringLiteral("/index.json"));
    if (index.open(QIODevice::ReadOnly))
        m_index = QJsonDocument::fromJson(index.readAll()).array().toVariantList();
    if (!s.value(QStringLiteral("samples")).toBool()) {
        // The first start: four sample activities, as a watch would write them (the ride as FIT).
        s.setValue(QStringLiteral("samples"), true);
        QStringList added, skipped;
        for (const Track &t : sampleTracks(QDateTime::currentSecsSinceEpoch()))
            addTrack(t, t.sport == Sport::Ride, &added, &skipped);
    }
}

QString Library::dir() const { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/activities"); }

Track Library::load(const QString &file) const
{
    QFile f(dir() + QLatin1Char('/') + file);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    const QByteArray bytes = f.readAll();
    QString error;
    if (isFit(bytes))
        return readFit(bytes, &error);
    const QList<Track> tracks = readGpx(bytes, &error);
    return tracks.value(0);
}

QVariantMap Library::indexEntry(const QString &file, const Track &t) const
{
    const Stats s = t.stats();
    return {{QStringLiteral("file"), file}, {QStringLiteral("name"), t.name}, {QStringLiteral("sport"), sportName(t.sport)},
            {QStringLiteral("start"), std::isnan(s.start) ? 0.0 : s.start}, {QStringLiteral("distance"), s.distance},
            {QStringLiteral("moving"), s.moving}, {QStringLiteral("elapsed"), s.elapsed}, {QStringLiteral("climb"), s.climb}};
}

void Library::saveIndex()
{
    std::sort(m_index.begin(), m_index.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("start")).toDouble() > b.toMap().value(QStringLiteral("start")).toDouble();
    });
    QSaveFile f(dir() + QStringLiteral("/index.json"));
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(QJsonArray::fromVariantList(m_index)).toJson(QJsonDocument::Compact));
        f.commit();
    }
    emit activitiesChanged();
}

void Library::addTrack(const Track &t, bool fit, QStringList *added, QStringList *skipped)
{
    const QVariantMap entry = indexEntry(QString(), t);
    // One already here: the same start and about the same distance.
    for (const QVariant &v : m_index) {
        const QVariantMap m = v.toMap();
        if (std::abs(m.value(QStringLiteral("start")).toDouble() - entry.value(QStringLiteral("start")).toDouble()) < 1
            && std::abs(m.value(QStringLiteral("distance")).toDouble() - entry.value(QStringLiteral("distance")).toDouble()) < 50) {
            *skipped << t.name;
            return;
        }
    }
    QString stem = t.name.toLower().replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
    if (stem.isEmpty())
        stem = QStringLiteral("activity");
    QString file = stem + (fit ? QStringLiteral(".fit") : QStringLiteral(".gpx"));
    for (int n = 2; QFile::exists(dir() + QLatin1Char('/') + file); ++n)
        file = stem + QStringLiteral("-%1").arg(n) + (fit ? QStringLiteral(".fit") : QStringLiteral(".gpx"));
    QSaveFile out(dir() + QLatin1Char('/') + file); // on the disk before the index names it
    if (!out.open(QIODevice::WriteOnly))
        return;
    out.write(fit ? writeFit(t) : writeGpx(t));
    if (!out.commit())
        return;
    QVariantMap e = indexEntry(file, t);
    m_index << e;
    *added << t.name;
    saveIndex();
}

QString Library::importFiles(const QList<QUrl> &files)
{
    QStringList added, skipped, failed;
    for (const QUrl &url : files) {
        QFile f(fileArg(url));
        if (!f.open(QIODevice::ReadOnly)) {
            failed << f.errorString();
            continue;
        }
        const QByteArray bytes = f.readAll();
        QString error;
        if (isFit(bytes)) {
            Track t = readFit(bytes, &error);
            if (t.name.isEmpty())
                t.name = QStringLiteral("%1 %2").arg(sportName(t.sport), QDateTime::fromSecsSinceEpoch(qint64(t.points.value(0).time)).toString(QStringLiteral("d MMM yyyy")));
            if (error.isEmpty())
                addTrack(t, true, &added, &skipped);
        } else {
            // A GPX file with several tracks gives several activities.
            for (const Track &t : readGpx(bytes, &error))
                addTrack(t, false, &added, &skipped);
        }
        if (!error.isEmpty())
            failed << url.fileName() + QStringLiteral(": ") + error;
    }
    QStringList said;
    if (!added.isEmpty()) said << tr("Added %1.").arg(added.join(QStringLiteral(", ")));
    if (!skipped.isEmpty()) said << tr("Already here: %1.").arg(skipped.join(QStringLiteral(", ")));
    said += failed;
    return said.join(QLatin1Char(' '));
}

QString Library::exportGpx(int index, const QUrl &file)
{
    const Track t = load(m_index.value(index).toMap().value(QStringLiteral("file")).toString());
    QFile out(fileArg(file));
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return out.errorString();
    out.write(writeGpx(t));
    return {};
}

void Library::remove(int index)
{
    if (index < 0 || index >= m_index.size())
        return;
    QFile::remove(dir() + QLatin1Char('/') + m_index[index].toMap().value(QStringLiteral("file")).toString());
    m_index.removeAt(index);
    if (m_current == index) {
        m_current = -1;
        m_track = {};
        emit currentChanged();
    }
    saveIndex();
}

void Library::open(int index)
{
    m_current = index;
    m_track = load(m_index.value(index).toMap().value(QStringLiteral("file")).toString());
    // FIT files carry no name: the index has it.
    m_track.name = m_index.value(index).toMap().value(QStringLiteral("name")).toString();
    emit currentChanged();
}

QVariantMap Library::lastMonth() const
{
    const double since = QDateTime::currentSecsSinceEpoch() - 30 * 86400.0;
    double d = 0, t = 0, c = 0;
    int n = 0;
    for (const QVariant &v : m_index) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("start")).toDouble() < since)
            continue;
        ++n;
        d += m.value(QStringLiteral("distance")).toDouble();
        t += m.value(QStringLiteral("moving")).toDouble();
        c += m.value(QStringLiteral("climb")).toDouble();
    }
    return {{QStringLiteral("count"), n}, {QStringLiteral("distance"), formatDistance(d)}, {QStringLiteral("time"), clock(t)},
            {QStringLiteral("climb"), m_miles ? QStringLiteral("%1 ft").arg(qRound(c * 3.28084)) : QStringLiteral("%1 m").arg(qRound(c))}};
}

QString Library::formatDistance(double m) const
{
    const QLocale en(QLocale::English);
    return m_miles ? en.toString(m / kMile, 'f', 2) + QStringLiteral(" mi") : en.toString(m / 1000, 'f', 2) + QStringLiteral(" km");
}

QString Library::pace(double v, Sport s) const
{
    if (v <= 0)
        return QStringLiteral("–");
    // Speed on a bike, pace on foot.
    if (s == Sport::Ride)
        return m_miles ? QString::number(v * 2.23694, 'f', 1) + QStringLiteral(" mph") : QString::number(v * 3.6, 'f', 1) + QStringLiteral(" km/h");
    return clock((m_miles ? kMile : 1000) / v) + (m_miles ? QStringLiteral(" /mi") : QStringLiteral(" /km"));
}

QVariantMap Library::summary() const
{
    if (m_track.points.isEmpty())
        return {};
    const Stats s = m_track.stats();
    auto height = [this](double m) {
        return std::isnan(m) ? QStringLiteral("–") : m_miles ? QStringLiteral("%1 ft").arg(qRound(m * 3.28084)) : QStringLiteral("%1 m").arg(qRound(m));
    };
    const QLocale en(QLocale::English);
    return {{QStringLiteral("name"), m_track.name}, {QStringLiteral("sport"), sportName(m_track.sport)},
            {QStringLiteral("when"), std::isnan(s.start) ? QString() : en.toString(QDateTime::fromSecsSinceEpoch(qint64(s.start)), QStringLiteral("dddd d MMMM yyyy, HH:mm"))},
            {QStringLiteral("distance"), formatDistance(s.distance)}, {QStringLiteral("moving"), clock(s.moving)},
            {QStringLiteral("elapsed"), clock(s.elapsed)}, {QStringLiteral("pace"), pace(s.moving > 0 ? s.distance / s.moving : 0, m_track.sport)},
            {QStringLiteral("paceLabel"), m_track.sport == Sport::Ride ? tr("Average speed") : tr("Average pace")},
            {QStringLiteral("climb"), height(s.climb)}, {QStringLiteral("highest"), height(s.eleMax)},
            {QStringLiteral("avgHr"), std::isnan(s.avgHr) ? QStringLiteral("–") : QStringLiteral("%1 bpm").arg(qRound(s.avgHr))},
            {QStringLiteral("maxHr"), s.maxHr < 0 ? QStringLiteral("–") : QStringLiteral("%1 bpm").arg(s.maxHr)},
            {QStringLiteral("power"), std::isnan(s.avgPower) ? QStringLiteral("–") : QStringLiteral("%1 W").arg(qRound(s.avgPower))},
            {QStringLiteral("topSpeed"), m_miles ? QString::number(s.maxSpeed * 2.23694, 'f', 1) + QStringLiteral(" mph") : QString::number(s.maxSpeed * 3.6, 'f', 1) + QStringLiteral(" km/h")},
            {QStringLiteral("hasHr"), s.maxHr >= 0}, {QStringLiteral("points"), m_track.points.size()}};
}

QVariantList Library::profile() const
{
    QVariantList out;
    const QList<double> cum = m_track.cumulative(), speed = m_track.speeds(20);
    const int n = int(m_track.points.size());
    const int step = std::max(1, n / 400);
    for (int i = 0; i < n; i += step) {
        const Point &p = m_track.points[i];
        out << QVariantMap{{QStringLiteral("i"), i}, {QStringLiteral("d"), cum[i]}, {QStringLiteral("ele"), p.ele}, {QStringLiteral("hr"), p.hr},
                           {QStringLiteral("time"), std::isnan(p.time) ? 0.0 : p.time - m_track.points[0].time}, {QStringLiteral("speed"), speed[i]}};
    }
    return out;
}

int Library::nearest(double fraction) const
{
    const QList<double> cum = m_track.cumulative();
    if (cum.isEmpty())
        return -1;
    const double target = cum.last() * std::clamp(fraction, 0.0, 1.0);
    return int(std::lower_bound(cum.begin(), cum.end(), target) - cum.begin());
}

QVariantList Library::splits() const
{
    QVariantList out;
    const double every = m_miles ? kMile : 1000;
    int n = 0;
    for (const Split &s : m_track.splits(every)) {
        ++n;
        out << QVariantMap{{QStringLiteral("n"), s.distance < every * 0.98 ? QString::number(s.distance / every, 'f', 2) : QString::number(n)},
                           {QStringLiteral("time"), std::isnan(s.time) ? QStringLiteral("–") : clock(s.time)},
                           {QStringLiteral("pace"), pace(std::isnan(s.time) || s.time <= 0 ? 0 : s.distance / s.time, m_track.sport)},
                           {QStringLiteral("climb"), m_miles ? QStringLiteral("+%1 ft").arg(qRound(s.climb * 3.28084)) : QStringLiteral("+%1 m").arg(qRound(s.climb))},
                           {QStringLiteral("hr"), std::isnan(s.hr) ? QStringLiteral("–") : QString::number(qRound(s.hr))}};
    }
    return out;
}

QVariantList Library::zones() const
{
    // Five zones from the maximum: below 60 %, 60–70, 70–80, 80–90, 90 % and up.
    const QList<int> bounds{qRound(m_maxHr * 0.6), qRound(m_maxHr * 0.7), qRound(m_maxHr * 0.8), qRound(m_maxHr * 0.9)};
    const QList<double> secs = m_track.zones(bounds);
    double total = 0;
    for (double s : secs)
        total += s;
    QVariantList out;
    const QStringList names{tr("Easy"), tr("Steady"), tr("Tempo"), tr("Threshold"), tr("Maximum")};
    for (int z = 0; z < secs.size(); ++z)
        out << QVariantMap{{QStringLiteral("name"), names[z]},
                           {QStringLiteral("range"), z == 0 ? QStringLiteral("< %1").arg(bounds[0]) : z == 4 ? QStringLiteral("%1+").arg(bounds[3]) : QStringLiteral("%1–%2").arg(bounds[z - 1]).arg(bounds[z] - 1)},
                           {QStringLiteral("time"), clock(secs[z])}, {QStringLiteral("fraction"), total > 0 ? secs[z] / total : 0.0}};
    return out;
}

QVariantList Library::mapTrack(const QString &by) const
{
    QVariantList out;
    const QList<double> speed = by == u"speed" ? m_track.speeds(20) : QList<double>();
    for (int i = 0; i < m_track.points.size(); ++i) {
        const Point &p = m_track.points[i];
        const double v = by == u"speed" ? speed[i] : by == u"hr" ? (p.hr >= 0 ? p.hr : NAN) : by == u"ele" ? p.ele : NAN;
        out << QVariant(QVariantList{p.lat, p.lon, v});
    }
    return out;
}

QVariantList Library::terrain() const
{
    QVariantList out;
    for (const Point &p : m_track.points)
        out << QVariant(QVariantList{p.lat, p.lon, std::isnan(p.ele) ? 0.0 : p.ele});
    return out;
}

void Library::setMiles(bool m) { m_miles = m; QSettings().setValue(QStringLiteral("miles"), m); emit settingsChanged(); emit currentChanged(); emit activitiesChanged(); }
void Library::setMaxHr(int hr) { m_maxHr = hr; QSettings().setValue(QStringLiteral("maxHr"), hr); emit settingsChanged(); emit currentChanged(); }
void Library::setTiles(bool t) { m_tiles = t; Tiles::instance()->setOffline(!t); QSettings().setValue(QStringLiteral("tiles"), t); emit settingsChanged(); }
