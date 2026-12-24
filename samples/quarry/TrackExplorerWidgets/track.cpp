#include "track.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QTimeZone>

#include <functional>

Sport guessSport(const QString &text)
{
    const QString s = text.toLower();
    if (s.contains(QLatin1String("run"))) return Sport::Run;
    if (s.contains(QLatin1String("bik")) || s.contains(QLatin1String("cycl")) || s.contains(QLatin1String("ride"))) return Sport::Ride;
    if (s.contains(QLatin1String("hik")) || s.contains(QLatin1String("trek")) || s.contains(QLatin1String("mountain"))) return Sport::Hike;
    if (s.contains(QLatin1String("walk"))) return Sport::Walk;
    return Sport::Other;
}

QString sportName(Sport s)
{
    switch (s) {
    case Sport::Run: return QCoreApplication::translate("Track", "Run");
    case Sport::Ride: return QCoreApplication::translate("Track", "Ride");
    case Sport::Hike: return QCoreApplication::translate("Track", "Hike");
    case Sport::Walk: return QCoreApplication::translate("Track", "Walk");
    default: return QCoreApplication::translate("Track", "Activity");
    }
}

double distance(const Point &a, const Point &b)
{
    const double r = 6371008.8, rad = M_PI / 180;
    const double p1 = a.lat * rad, p2 = b.lat * rad, dp = p2 - p1, dl = (b.lon - a.lon) * rad;
    const double h = std::pow(std::sin(dp / 2), 2) + std::cos(p1) * std::cos(p2) * std::pow(std::sin(dl / 2), 2);
    return 2 * r * std::asin(std::min(1.0, std::sqrt(h)));
}

// Climb and descent, counting a change only once it passes the threshold: GPS and barometers
// jitter, and summing every wiggle doubles the climb on flat ground.
std::pair<double, double> climb(const QList<double> &eles, double threshold)
{
    double up = 0, down = 0, anchor = NAN;
    for (double e : eles) {
        if (std::isnan(anchor)) {
            anchor = e;
        } else if (e - anchor >= threshold) {
            up += e - anchor;
            anchor = e;
        } else if (anchor - e >= threshold) {
            down += anchor - e;
            anchor = e;
        }
    }
    return {up, down};
}

QString clock(double seconds)
{
    const qint64 s = qRound64(std::max(0.0, seconds));
    return s >= 3600 ? QStringLiteral("%1:%2:%3").arg(s / 3600).arg(s / 60 % 60, 2, 10, QLatin1Char('0')).arg(s % 60, 2, 10, QLatin1Char('0'))
                     : QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
}

QList<double> Track::cumulative() const
{
    QList<double> out;
    double d = 0;
    for (int i = 0; i < points.size(); ++i) {
        if (i)
            d += distance(points[i - 1], points[i]);
        out << d;
    }
    return out;
}

Stats Track::stats() const
{
    Stats s;
    if (points.isEmpty())
        return s;
    const double stopped = sport == Sport::Ride ? 1.0 : 0.3; // m/s
    double hrSum = 0, hrTime = 0, pwSum = 0, pwTime = 0;
    for (int i = 1; i < points.size(); ++i) {
        const Point &a = points[i - 1], &b = points[i];
        const double d = distance(a, b);
        s.distance += d;
        const double dt = b.time - a.time;
        if (dt > 0) {
            const double v = d / dt;
            if (v >= stopped && dt < 60) // a pause over a minute isn't moving, however far it says
                s.moving += dt;
            if (dt <= 30 && v < 120)
                s.maxSpeed = std::max(s.maxSpeed, v);
            if (b.hr >= 0) { hrSum += b.hr * dt; hrTime += dt; }
            if (b.power >= 0) { pwSum += b.power * dt; pwTime += dt; }
        }
    }
    for (const Point &p : points)
        if (!std::isnan(p.time)) { s.start = p.time; break; }
    for (auto it = points.crbegin(); it != points.crend(); ++it)
        if (!std::isnan(it->time)) { s.elapsed = std::max(0.0, it->time - s.start); break; }
    QList<double> eles;
    for (const Point &p : points) {
        if (!std::isnan(p.ele)) {
            eles << p.ele;
            s.eleMin = std::isnan(s.eleMin) ? p.ele : std::min(s.eleMin, p.ele);
            s.eleMax = std::isnan(s.eleMax) ? p.ele : std::max(s.eleMax, p.ele);
        }
        s.maxHr = std::max(s.maxHr, p.hr);
    }
    std::tie(s.climb, s.descent) = climb(eles, 3.0);
    if (hrTime > 0) s.avgHr = hrSum / hrTime;
    if (pwTime > 0) s.avgPower = pwSum / pwTime;
    return s;
}

QList<Split> Track::splits(double every) const
{
    const QList<double> cum = cumulative();
    QList<Split> out;
    int start = 0;
    double next = every;
    for (int i = 1; i < points.size(); ++i) {
        const bool last = i + 1 == points.size();
        if (cum[i] < next && !last)
            continue;
        Split s;
        s.distance = cum[i] - cum[start];
        s.time = points[i].time - points[start].time;
        QList<double> eles;
        double hr = 0;
        int hrN = 0;
        for (int k = start; k <= i; ++k) {
            if (!std::isnan(points[k].ele)) eles << points[k].ele;
            if (points[k].hr >= 0) { hr += points[k].hr; ++hrN; }
        }
        std::tie(s.climb, s.descent) = climb(eles, 1.0);
        if (hrN) s.hr = hr / hrN;
        out << s;
        start = i;
        next += every;
    }
    return out;
}

QList<double> Track::zones(const QList<int> &bounds) const
{
    QList<double> out(bounds.size() + 1, 0.0);
    for (int i = 1; i < points.size(); ++i) {
        const double dt = points[i].time - points[i - 1].time;
        const int h = points[i].hr;
        if (h >= 0 && dt > 0 && dt < 60) {
            int z = 0;
            for (int b : bounds)
                z += h >= b;
            out[z] += dt;
        }
    }
    return out;
}

QList<double> Track::speeds(double window) const
{
    const int n = int(points.size());
    const QList<double> cum = cumulative();
    QList<double> out(n, 0.0);
    int lo = 0, hi = 0;
    for (int i = 0; i < n; ++i) {
        const double t = points[i].time;
        if (std::isnan(t))
            continue;
        while (lo < i && points[lo].time < t - window / 2) ++lo;
        hi = std::max(hi, i);
        while (hi + 1 < n && points[hi + 1].time <= t + window / 2) ++hi;
        const int a = std::min(lo, std::max(0, i - 1)), b = std::max(hi, std::min(i + 1, n - 1));
        if (points[b].time > points[a].time)
            out[i] = (cum[b] - cum[a]) / (points[b].time - points[a].time);
    }
    return out;
}

// --- GPX ---

QList<Track> readGpx(const QByteArray &xml, QString *error)
{
    QList<Track> out;
    QXmlStreamReader r(xml);
    Track current;
    Point p;
    QString fileName, element;
    bool inPoint = false, inTrack = false, inExtensions = false;
    auto flush = [&] {
        if (!current.points.isEmpty()) {
            if (current.name.isEmpty())
                current.name = fileName;
            out << current;
        }
        current = Track{};
    };
    while (!r.atEnd()) {
        r.readNext();
        const QString name = r.name().toString();
        if (r.isStartElement()) {
            element = name;
            if (name == u"trk" || name == u"rte") {
                flush();
                inTrack = true;
            } else if (name == u"trkpt" || name == u"rtept") {
                p = Point{};
                p.lat = r.attributes().value(QStringLiteral("lat")).toDouble();
                p.lon = r.attributes().value(QStringLiteral("lon")).toDouble();
                inPoint = true;
            } else if (name == u"extensions") {
                inExtensions = true;
            }
        } else if (r.isEndElement()) {
            if (name == u"trkpt" || name == u"rtept") {
                current.points << p;
                inPoint = false;
            } else if (name == u"trk" || name == u"rte") {
                flush();
                inTrack = false;
            } else if (name == u"extensions") {
                inExtensions = false;
            }
            element.clear();
        } else if (r.isCharacters() && !r.isWhitespace()) {
            const QString text = r.text().toString().trimmed();
            if (inPoint) {
                if (element == u"ele") p.ele = text.toDouble();
                else if (element == u"time") p.time = QDateTime::fromString(text, Qt::ISODateWithMs).toMSecsSinceEpoch() / 1000.0;
                else if (element == u"hr" || element == u"heartrate") p.hr = text.toInt();
                else if (element == u"cad" || element == u"cadence") p.cadence = text.toInt();
                else if (element == u"power" || element == u"PowerInWatts") p.power = text.toInt();
            } else if (inTrack && !inExtensions && element == u"name") {
                current.name = text;
            } else if (inTrack && element == u"type") {
                current.sport = guessSport(text);
            } else if (!inTrack && element == u"name") {
                fileName = text;
            }
        }
    }
    flush();
    if (r.hasError() && out.isEmpty())
        *error = QCoreApplication::translate("Track", "It isn't a GPX file: %1").arg(r.errorString());
    else if (out.isEmpty())
        *error = QCoreApplication::translate("Track", "The GPX file has no tracks in it.");
    for (Track &t : out)
        if (t.sport == Sport::Other)
            t.sport = guessSport(t.name);
    return out;
}

QByteArray writeGpx(const Track &t)
{
    QByteArray out;
    QXmlStreamWriter w(&out);
    w.setAutoFormatting(true);
    w.writeStartDocument();
    w.writeStartElement(QStringLiteral("gpx"));
    w.writeAttribute(QStringLiteral("version"), QStringLiteral("1.1"));
    w.writeAttribute(QStringLiteral("creator"), QStringLiteral("Track Explorer (Qt)"));
    w.writeAttribute(QStringLiteral("xmlns"), QStringLiteral("http://www.topografix.com/GPX/1/1"));
    w.writeAttribute(QStringLiteral("xmlns:gpxtpx"), QStringLiteral("http://www.garmin.com/xmlschemas/TrackPointExtension/v1"));
    w.writeStartElement(QStringLiteral("trk"));
    w.writeTextElement(QStringLiteral("name"), t.name);
    w.writeTextElement(QStringLiteral("type"), sportName(t.sport).toLower());
    w.writeStartElement(QStringLiteral("trkseg"));
    for (const Point &p : t.points) {
        w.writeStartElement(QStringLiteral("trkpt"));
        w.writeAttribute(QStringLiteral("lat"), QString::number(p.lat, 'f', 7));
        w.writeAttribute(QStringLiteral("lon"), QString::number(p.lon, 'f', 7));
        if (!std::isnan(p.ele))
            w.writeTextElement(QStringLiteral("ele"), QString::number(p.ele, 'f', 1));
        if (!std::isnan(p.time))
            w.writeTextElement(QStringLiteral("time"), QDateTime::fromSecsSinceEpoch(qint64(p.time), QTimeZone::UTC).toString(Qt::ISODate));
        if (p.hr >= 0 || p.cadence >= 0) {
            w.writeStartElement(QStringLiteral("extensions"));
            w.writeStartElement(QStringLiteral("gpxtpx:TrackPointExtension"));
            if (p.hr >= 0) w.writeTextElement(QStringLiteral("gpxtpx:hr"), QString::number(p.hr));
            if (p.cadence >= 0) w.writeTextElement(QStringLiteral("gpxtpx:cad"), QString::number(p.cadence));
            w.writeEndElement();
            w.writeEndElement();
        }
        w.writeEndElement();
    }
    w.writeEndDocument();
    return out;
}

// --- FIT: just what a track needs, by a small decoder that follows the definitions and
// skips everything else, developer fields included. ---

static const double kFitEpoch = 631065600.0; // 1989-12-31 00:00 UTC
static const double kSemicircle = 180.0 / 2147483648.0;
enum { RECORD = 20, SESSION = 18, SPORT = 12 };

bool isFit(const QByteArray &b) { return b.size() >= 12 && b.mid(8, 4) == ".FIT"; }

static std::optional<qint64> fitValue(const uchar *b, int avail, bool big, quint8 base)
{
    const int t = base & 0x1f;
    const bool isSigned = t == 1 || t == 3 || t == 5 || t == 14;
    int size;
    switch (t) {
    case 0: case 1: case 2: case 10: case 13: size = 1; break;
    case 3: case 4: case 11: size = 2; break;
    case 5: case 6: case 12: case 8: size = 4; break;
    default: return std::nullopt;
    }
    if (avail < size)
        return std::nullopt;
    quint64 raw = 0;
    for (int i = 0; i < size; ++i)
        raw = raw << 8 | (big ? b[i] : b[size - 1 - i]);
    const quint64 invalid = t == 1 ? 0x7f : t == 3 ? 0x7fff : t == 5 ? 0x7fffffff : (t >= 10 && t <= 12) ? 0 : (size == 8 ? ~0ULL : (1ULL << (size * 8)) - 1);
    if (raw == invalid)
        return std::nullopt;
    if (isSigned) {
        const int shift = 64 - size * 8;
        return qint64(raw << shift) >> shift;
    }
    return qint64(raw);
}

static Sport fitSport(qint64 n)
{
    switch (n) {
    case 1: return Sport::Run;
    case 2: return Sport::Ride;
    case 11: return Sport::Walk;
    case 17: return Sport::Hike;
    default: return Sport::Other;
    }
}

Track readFit(const QByteArray &bytes, QString *error)
{
    Track track;
    if (!isFit(bytes)) {
        *error = QCoreApplication::translate("Track", "It isn't a FIT file.");
        return track;
    }
    struct Def { bool big = false; int global = -1; QList<std::array<quint8, 3>> fields; int devSize = 0; };
    const auto *b = reinterpret_cast<const uchar *>(bytes.constData());
    const int header = b[0];
    const quint32 size = b[4] | b[5] << 8 | b[6] << 16 | quint32(b[7]) << 24;
    const int end = int(std::min<qint64>(header + qint64(size), bytes.size()));
    Def defs[16];
    int at = header;
    qint64 lastTime = -1;
    const QString cut = QCoreApplication::translate("Track", "The FIT file stops part-way through a message.");
    while (at < end) {
        const quint8 h = b[at++];
        if (!(h & 0x80) && (h & 0x40)) { // a definition
            if (at + 5 > end) { *error = cut; return track; }
            Def d;
            d.big = b[at + 1] == 1;
            d.global = d.big ? (b[at + 2] << 8 | b[at + 3]) : (b[at + 3] << 8 | b[at + 2]);
            const int n = b[at + 4];
            at += 5;
            if (at + n * 3 > end) { *error = cut; return track; }
            for (int i = 0; i < n; ++i)
                d.fields.append({b[at + i * 3], b[at + i * 3 + 1], b[at + i * 3 + 2]});
            at += n * 3;
            if (h & 0x20) {
                const int nd = b[at++];
                for (int i = 0; i < nd; ++i)
                    d.devSize += b[at + i * 3 + 1];
                at += nd * 3;
            }
            defs[h & 0x0f] = d;
            continue;
        }
        // A data message, maybe with a compressed time in its header.
        const int local = (h & 0x80) ? (h >> 5) & 0x03 : h & 0x0f;
        const Def &def = defs[local];
        if (def.global < 0) {
            *error = QCoreApplication::translate("Track", "The FIT file uses a message it never defined.");
            return track;
        }
        qint64 time = -1;
        if ((h & 0x80) && lastTime >= 0) {
            const int o = h & 0x1f;
            time = (lastTime & ~0x1fLL) | o;
            if (o < (lastTime & 0x1f))
                time += 0x20;
        }
        Point p;
        std::optional<qint64> lat, lon;
        double alt = NAN;
        for (const auto &f : def.fields) {
            if (at + f[1] > end) { *error = cut; return track; }
            const auto v = fitValue(b + at, f[1], def.big, f[2]);
            at += f[1];
            const int num = f[0];
            if (num == 253) { if (v) time = *v; continue; }
            if (def.global == RECORD) {
                if (num == 0) lat = v;
                else if (num == 1) lon = v;
                else if (num == 2 && std::isnan(alt) && v) alt = *v / 5.0 - 500;
                else if (num == 78 && v) alt = *v / 5.0 - 500;
                else if (num == 3 && v) p.hr = int(*v);
                else if (num == 4 && v) p.cadence = int(*v);
                else if (num == 7 && v) p.power = int(*v);
            } else if ((def.global == SESSION && num == 5) || (def.global == SPORT && num == 0)) {
                if (v) track.sport = fitSport(*v);
            }
        }
        at += def.devSize;
        if (time >= 0)
            lastTime = time;
        if (def.global == RECORD && lat && lon) {
            p.lat = *lat * kSemicircle;
            p.lon = *lon * kSemicircle;
            p.ele = alt;
            p.time = time >= 0 ? time + kFitEpoch : NAN;
            track.points << p;
        }
    }
    if (track.points.isEmpty())
        *error = QCoreApplication::translate("Track", "The FIT file has no positions in it (an indoor workout?).");
    return track;
}

static quint16 fitCrc(const QByteArray &bytes)
{
    static const quint16 T[16] = {0x0000, 0xCC01, 0xD801, 0x1400, 0xF001, 0x3C00, 0x2800, 0xE401,
                                  0xA001, 0x6C00, 0x7800, 0xB401, 0x5000, 0x9C01, 0x8801, 0x4400};
    quint16 c = 0;
    for (const char ch : bytes) {
        const quint8 byte = quint8(ch);
        quint16 t = T[c & 0xf];
        c = (c >> 4) & 0x0fff;
        c = c ^ t ^ T[byte & 0xf];
        t = T[c & 0xf];
        c = (c >> 4) & 0x0fff;
        c = c ^ t ^ T[(byte >> 4) & 0xf];
    }
    return c;
}

template <typename T> static void le(QByteArray &out, T v)
{
    for (size_t i = 0; i < sizeof(T); ++i)
        out.append(char((quint64(v) >> (8 * i)) & 0xff));
}

QByteArray writeFit(const Track &t)
{
    QByteArray data;
    // Local 0: record = timestamp, lat, long, altitude, heart rate, cadence, power.
    data.append("\x40\x00\x00", 3);
    le<quint16>(data, RECORD);
    const uchar def[] = {7, 253, 4, 0x86, 0, 4, 0x85, 1, 4, 0x85, 2, 2, 0x84, 3, 1, 0x02, 4, 1, 0x02, 7, 2, 0x84};
    data.append(reinterpret_cast<const char *>(def), sizeof(def));
    for (const Point &p : t.points) {
        data.append(char(0));
        le<quint32>(data, std::isnan(p.time) ? 0xffffffffu : quint32(std::max(0.0, p.time - kFitEpoch)));
        le<qint32>(data, qint32(std::lround(p.lat / kSemicircle)));
        le<qint32>(data, qint32(std::lround(p.lon / kSemicircle)));
        le<quint16>(data, std::isnan(p.ele) ? 0xffff : quint16(std::clamp(std::round((p.ele + 500) * 5), 0.0, 65534.0)));
        data.append(char(p.hr < 0 ? 0xff : std::min(p.hr, 254)));
        data.append(char(p.cadence < 0 ? 0xff : std::min(p.cadence, 254)));
        le<quint16>(data, p.power < 0 ? 0xffff : quint16(std::min(p.power, 65534)));
    }
    // Local 1: session = sport.
    data.append("\x41\x00\x00", 3);
    le<quint16>(data, SESSION);
    data.append("\x01\x05\x01\x00\x01", 5);
    data.append(char(t.sport == Sport::Run ? 1 : t.sport == Sport::Ride ? 2 : t.sport == Sport::Walk ? 11 : t.sport == Sport::Hike ? 17 : 0));
    QByteArray out("\x0e\x20", 2);
    le<quint16>(out, 2195);
    le<quint32>(out, quint32(data.size()));
    out.append(".FIT");
    le<quint16>(out, fitCrc(out));
    out.append(data);
    le<quint16>(out, fitCrc(out));
    return out;
}

// --- Samples: made by the app, so they can be shared freely ---

// A smooth path (Catmull-Rom) through the waypoints, points about `spacing` metres apart.
static QList<QPair<double, double>> path(const QList<QPair<double, double>> &way, double spacing)
{
    QList<QPair<double, double>> out;
    const int n = int(way.size());
    for (int i = 0; i < n - 1; ++i) {
        const auto p0 = way[std::max(0, i - 1)], p1 = way[i], p2 = way[i + 1], p3 = way[std::min(i + 2, n - 1)];
        Point a, b;
        a.lat = p1.first; a.lon = p1.second; b.lat = p2.first; b.lon = p2.second;
        const int steps = std::max(1, int(std::ceil(distance(a, b) / spacing)));
        for (int s = 0; s < steps; ++s) {
            const double t = double(s) / steps, t2 = t * t, t3 = t2 * t;
            auto f = [&](double a, double b, double c, double d) {
                return 0.5 * (2 * b + (-a + c) * t + (2 * a - 5 * b + 4 * c - d) * t2 + (-a + 3 * b - 3 * c + d) * t3);
            };
            out.append({f(p0.first, p1.first, p2.first, p3.first), f(p0.second, p1.second, p2.second, p3.second)});
        }
    }
    out << way.last();
    return out;
}

static double wobble(int i, double k)
{
    return (std::sin(i * 0.37) * 0.6 + std::sin(i * 1.13) * 0.3 + std::sin(i * 2.71) * 0.1) * k;
}

// Walks a path at a speed that slows uphill, with a heart rate that follows the effort.
static Track activity(const QString &name, Sport sport, const QList<QPair<double, double>> &way, double start, double flatSpeed,
                      const std::function<double(double)> &ele, bool hr, bool power)
{
    const auto pts = path(way, 6.0);
    auto pt = [](const QPair<double, double> &x) { Point p; p.lat = x.first; p.lon = x.second; return p; };
    double total = 0;
    for (int i = 1; i < pts.size(); ++i)
        total += distance(pt(pts[i - 1]), pt(pts[i]));
    Track track;
    track.name = name;
    track.sport = sport;
    double t = start, d = 0, effort = 0.3, lastE = ele(0);
    double lastTime = NAN;
    for (int i = 0; i < pts.size(); ++i) {
        if (i > 0) {
            const double step = distance(pt(pts[i - 1]), pt(pts[i]));
            d += step;
            const double e = ele(d / total);
            const double grade = std::clamp((e - lastE) / std::max(step, 0.1), -0.3, 0.3);
            lastE = e;
            const double speed = std::clamp(flatSpeed * (1 - grade * (sport == Sport::Ride ? 4.0 : 2.8)) * (1 + wobble(i / 25, 0.08)),
                                             flatSpeed * 0.4, flatSpeed * 1.6);
            t += step / speed;
            effort += (std::clamp(0.5 + grade * 3, 0.2, 1.0) - effort) * 0.02;
        }
        Point p = pt(pts[i]);
        p.ele = std::round((ele(d / total) + wobble(i / 8, 0.4)) * 10) / 10;
        p.time = std::round(t);
        if (hr) p.hr = int(std::round(88 + effort * 72 + wobble(i / 6 + 7, 3)));
        if (sport == Sport::Run) p.cadence = int(std::round(168 + wobble(i, 6)));
        if (power) p.power = int(std::round(std::max(0.0, 120 + effort * 180 + wobble(i, 25))));
        if (p.time != lastTime) // a record a second, as watches keep
            track.points << p;
        lastTime = p.time;
    }
    return track;
}

QList<Track> sampleTracks(double now)
{
    const double day = 86400, morning = std::floor(now / day) * day;
    const double pi = M_PI;
    return {
        activity(QStringLiteral("Lauterbrunnen ridge"), Sport::Hike,
                 {{46.5966, 7.9076}, {46.5989, 7.9162}, {46.6031, 7.9259}, {46.6078, 7.9330}, {46.6150, 7.9372}, {46.6219, 7.9395},
                  {46.6280, 7.9466}, {46.6230, 7.9560}, {46.6148, 7.9541}, {46.6065, 7.9455}, {46.5990, 7.9310}, {46.5966, 7.9076}},
                 morning - 2 * day + 8 * 3600, 1.25, [pi](double f) { return 800 + 950 * std::pow(std::sin(pi * f), 1.4); }, true, false),
        activity(QStringLiteral("Thames bridges loop"), Sport::Run,
                 {{51.5007, -0.1246}, {51.5033, -0.1196}, {51.5076, -0.1223}, {51.5101, -0.1180}, {51.5081, -0.0983}, {51.5045, -0.0865},
                  {51.5055, -0.0754}, {51.5028, -0.0870}, {51.5065, -0.0990}, {51.5053, -0.1100}, {51.5007, -0.1246}},
                 morning - 5 * day + 7 * 3600, 3.2, [](double f) { return 8 + 6 * std::sin(f * 9); }, true, false),
        activity(QStringLiteral("Girona hills"), Sport::Ride,
                 {{41.9794, 2.8214}, {41.9930, 2.8390}, {42.0220, 2.8640}, {42.0510, 2.8690}, {42.0750, 2.8560}, {42.0640, 2.8120},
                  {42.0390, 2.7800}, {42.0100, 2.7750}, {41.9870, 2.7980}, {41.9794, 2.8214}},
                 morning - 9 * day + 9 * 3600, 8.3, [pi](double f) { return 90 + 260 * std::abs(std::sin(pi * f * 2)) * (1 - f * 0.3); }, true, true),
        activity(QStringLiteral("Alfama evening walk"), Sport::Walk,
                 {{38.7076, -9.1365}, {38.7115, -9.1300}, {38.7139, -9.1334}, {38.7186, -9.1312}, {38.7139, -9.1270}, {38.7100, -9.1290}, {38.7076, -9.1365}},
                 morning - 14 * day + 18 * 3600, 1.3, [pi](double f) { return 20 + 70 * std::sin(pi * f); }, false, false),
    };
}
