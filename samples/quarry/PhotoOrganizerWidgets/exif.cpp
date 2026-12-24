#include "exif.h"

#include <QHash>
#include <QList>
#include <QTimeZone>
#include <QtEndian>

#include <cmath>

namespace Exif {
namespace {

// A TIFF structure: byte order, offsets from its start.
struct Tiff
{
    const uchar *d = nullptr;
    qsizetype n = 0;
    bool little = true;

    bool has(qsizetype at, qsizetype len) const { return at >= 0 && len >= 0 && at + len <= n; }
    quint16 u16(qsizetype at) const
    {
        if (!has(at, 2))
            return 0;
        return little ? qFromLittleEndian<quint16>(d + at) : qFromBigEndian<quint16>(d + at);
    }
    quint32 u32(qsizetype at) const
    {
        if (!has(at, 4))
            return 0;
        return little ? qFromLittleEndian<quint32>(d + at) : qFromBigEndian<quint32>(d + at);
    }
};

struct Entry
{
    quint16 type = 0;
    quint32 count = 0;
    qsizetype value = 0; // where the value is (inline in the entry, or at its offset)
};

constexpr int typeSize(quint16 t)
{
    switch (t) {
    case 1: case 2: case 6: case 7: return 1;  // byte, ascii, sbyte, undefined
    case 3: case 8: return 2;                  // short, sshort
    case 4: case 9: case 11: return 4;         // long, slong, float
    case 5: case 10: case 12: return 8;        // rational, srational, double
    default: return 0;
    }
}

// The entries of the directory at `at`: tag → where its value is.
QHash<quint16, Entry> directory(const Tiff &t, qsizetype at)
{
    QHash<quint16, Entry> out;
    const int count = t.u16(at);
    if (!t.has(at + 2, qsizetype(count) * 12))
        return out;
    for (int i = 0; i < count; ++i) {
        const qsizetype e = at + 2 + i * 12;
        Entry en{t.u16(e + 2), t.u32(e + 4), e + 8};
        const qint64 bytes = qint64(typeSize(en.type)) * en.count;
        if (bytes > 4)
            en.value = t.u32(e + 8);
        if (bytes == 0 || !t.has(en.value, bytes))
            continue;
        out.insert(t.u16(e), en);
    }
    return out;
}

QString ascii(const Tiff &t, const Entry *e)
{
    if (!e || e->type != 2)
        return {};
    QByteArray s(reinterpret_cast<const char *>(t.d + e->value), e->count);
    const int nul = s.indexOf('\0');
    if (nul >= 0)
        s.truncate(nul);
    return QString::fromUtf8(s).trimmed();
}

std::optional<double> number(const Tiff &t, const Entry *e, int index = 0)
{
    if (!e || quint32(index) >= e->count)
        return {};
    const qsizetype at = e->value + qsizetype(index) * typeSize(e->type);
    switch (e->type) {
    case 3: return t.u16(at);
    case 4: return t.u32(at);
    case 5: {
        const quint32 b = t.u32(at + 4);
        return b ? std::optional<double>(double(t.u32(at)) / b) : std::nullopt;
    }
    case 10: {
        const qint32 b = qint32(t.u32(at + 4));
        return b ? std::optional<double>(double(qint32(t.u32(at))) / b) : std::nullopt;
    }
    default: return {};
    }
}

QString trimNumber(double v, int decimals)
{
    QString s = QString::number(v, 'f', decimals);
    if (s.contains(QLatin1Char('.'))) {
        while (s.endsWith(QLatin1Char('0')))
            s.chop(1);
        if (s.endsWith(QLatin1Char('.')))
            s.chop(1);
    }
    return s;
}

Info readTiff(const Tiff &t)
{
    Info info;
    const QHash<quint16, Entry> ifd0 = directory(t, t.u32(4));
    QHash<quint16, Entry> sub, gps;
    if (auto e = ifd0.constFind(0x8769); e != ifd0.cend())
        sub = directory(t, t.u32(e->value));
    if (auto e = ifd0.constFind(0x8825); e != ifd0.cend())
        gps = directory(t, t.u32(e->value));
    auto find = [](const QHash<quint16, Entry> &h, quint16 tag) -> const Entry * {
        auto it = h.constFind(tag);
        return it == h.cend() ? nullptr : &*it;
    };
    auto any = [&](quint16 tag) { const Entry *e = find(sub, tag); return e ? e : find(ifd0, tag); };

    for (quint16 tag : {quint16(0x9003), quint16(0x0132)}) {
        const QString s = ascii(t, any(tag));
        for (const char *f : {"yyyy:MM:dd HH:mm:ss", "yyyy-MM-dd HH:mm:ss"}) {
            QDateTime d = QDateTime::fromString(s, QLatin1String(f));
            if (d.isValid() && d.date().year() > 1900) {
                d.setTimeZone(QTimeZone::UTC); // as written: the camera's own clock
                info.taken = d;
                break;
            }
        }
        if (info.taken.isValid())
            break;
    }
    const QString make = ascii(t, find(ifd0, 0x010f)), model = ascii(t, find(ifd0, 0x0110));
    const QString brand = make.section(QLatin1Char(' '), 0, 0);
    info.camera = (!make.isEmpty() && model.startsWith(brand, Qt::CaseInsensitive))
                      ? model : (make + QLatin1Char(' ') + model).trimmed();
    info.lens = ascii(t, any(0xa434));

    QStringList parts;
    if (auto v = number(t, any(0x829a)); v && *v > 0)
        parts << (*v < 1 ? QStringLiteral("1/%1 s").arg(qRound(1 / *v)) : trimNumber(*v, 1) + QStringLiteral(" s"));
    if (auto v = number(t, any(0x829d)); v && *v > 0)
        parts << QStringLiteral("f/") + trimNumber(*v, 1);
    if (auto v = number(t, any(0x8827)); v && *v > 0)
        parts << QStringLiteral("ISO %1").arg(qRound(*v));
    if (auto v = number(t, any(0x920a)); v && *v > 0)
        parts << QStringLiteral("%1 mm").arg(qRound(*v));
    info.exposure = parts.join(QStringLiteral(" · "));
    if (auto v = number(t, find(ifd0, 0x0112)))
        info.orientation = std::clamp(int(*v), 1, 8);

    auto dms = [&](quint16 tag) -> std::optional<double> {
        const Entry *e = find(gps, tag);
        auto d = number(t, e, 0), m = number(t, e, 1), s = number(t, e, 2);
        if (!d || !m || !s)
            return {};
        return *d + *m / 60 + *s / 3600;
    };
    auto lat = dms(2), lon = dms(4);
    if (lat && lon) {
        if (ascii(t, find(gps, 1)).startsWith(QLatin1Char('S')))
            *lat = -*lat;
        if (ascii(t, find(gps, 3)).startsWith(QLatin1Char('W')))
            *lon = -*lon;
        if (std::abs(*lat) <= 90 && std::abs(*lon) <= 180 && (*lat != 0 || *lon != 0))
            info.gps = std::make_pair(*lat, *lon);
    }
    return info;
}

Tiff tiffAt(const QByteArray &bytes, qsizetype at)
{
    Tiff t;
    if (at < 0 || at + 8 > bytes.size())
        return t;
    t.d = reinterpret_cast<const uchar *>(bytes.constData()) + at;
    t.n = bytes.size() - at;
    if (t.d[0] == 'I' && t.d[1] == 'I')
        t.little = true;
    else if (t.d[0] == 'M' && t.d[1] == 'M')
        t.little = false;
    else
        t.d = nullptr;
    return t;
}

} // namespace

Info read(const QByteArray &head)
{
    const auto *d = reinterpret_cast<const uchar *>(head.constData());
    if (head.size() >= 8 && (head.startsWith("II*") || head.startsWith("MM\0*")))
        if (Tiff t = tiffAt(head, 0); t.d)
            return readTiff(t);
    if (head.size() < 4 || d[0] != 0xff || d[1] != 0xd8)
        return {};
    // JPEG: walk the segments to APP1 "Exif\0\0".
    qsizetype at = 2;
    while (at + 4 <= head.size() && d[at] == 0xff) {
        const uchar marker = d[at + 1];
        const int len = qFromBigEndian<quint16>(d + at + 2);
        if (marker == 0xda || marker == 0xd9) // the picture itself: no EXIF after this
            break;
        if (marker == 0xe1 && head.mid(at + 4, 6) == QByteArray("Exif\0\0", 6))
            if (Tiff t = tiffAt(head, at + 10); t.d)
                return readTiff(t);
        at += 2 + len;
    }
    return {};
}

namespace {

// Writing: one directory (IFD) at a time, little-endian, offsets from the TIFF header.
struct Writer
{
    QByteArray out = QByteArray("II*\0\x08\0\0\0", 8);
    struct Field
    {
        quint16 tag, type;
        quint32 count;
        QByteArray bytes;
    };
    static QByteArray le16(quint16 v) { QByteArray b(2, 0); qToLittleEndian(v, b.data()); return b; }
    static QByteArray le32(quint32 v) { QByteArray b(4, 0); qToLittleEndian(v, b.data()); return b; }
    static Field asciiField(quint16 tag, const QString &s) { QByteArray b = s.toUtf8(); b.append('\0'); return {tag, 2, quint32(b.size()), b}; }
    static Field shortField(quint16 tag, quint16 v) { return {tag, 3, 1, le16(v)}; }
    static Field longField(quint16 tag, quint32 v) { return {tag, 4, 1, le32(v)}; }
    static Field rationals(quint16 tag, const QList<std::pair<quint32, quint32>> &r)
    {
        QByteArray b;
        for (auto [a, c] : r)
            b += le32(a) + le32(c);
        return {tag, 5, quint32(r.size()), b};
    }
    // Appends a directory; returns where each field's 4-byte value slot is.
    QList<qsizetype> ifd(const QList<Field> &fields)
    {
        const qsizetype start = out.size();
        qsizetype dataAt = start + 2 + fields.size() * 12 + 4;
        QByteArray table = le16(quint16(fields.size())), data;
        QList<qsizetype> valueAt;
        for (const Field &f : fields) {
            table += le16(f.tag) + le16(f.type) + le32(f.count);
            valueAt << start + table.size();
            if (f.bytes.size() <= 4) {
                table += f.bytes + QByteArray(4 - f.bytes.size(), 0);
            } else {
                table += le32(quint32(dataAt));
                data += f.bytes;
                if (f.bytes.size() % 2)
                    data += '\0';
                dataAt = start + 2 + fields.size() * 12 + 4 + data.size();
            }
        }
        table += le32(0);
        out += table + data;
        return valueAt;
    }
    void setLong(qsizetype at, quint32 v) { qToLittleEndian(v, out.data() + at); }
};

} // namespace

QByteArray segment(const QString &make, const QString &model, const QDateTime &taken,
                   int exposureDenominator, int fTimesTen, int iso, int focal,
                   std::optional<std::pair<double, double>> gps)
{
    Writer w;
    QList<Writer::Field> ifd0{Writer::asciiField(0x010f, make), Writer::asciiField(0x0110, model),
                              Writer::shortField(0x0112, 1), Writer::longField(0x8769, 0)};
    if (gps)
        ifd0 << Writer::longField(0x8825, 0);
    const QList<qsizetype> valueAt0 = w.ifd(ifd0);
    w.setLong(valueAt0[3], quint32(w.out.size()));
    w.ifd({Writer::rationals(0x829a, {{1, quint32(exposureDenominator)}}),
           Writer::rationals(0x829d, {{quint32(fTimesTen), 10}}),
           Writer::shortField(0x8827, quint16(iso)),
           Writer::asciiField(0x9003, taken.toString(QStringLiteral("yyyy:MM:dd HH:mm:ss"))),
           Writer::rationals(0x920a, {{quint32(focal), 1}})});
    if (gps) {
        w.setLong(valueAt0[4], quint32(w.out.size()));
        auto dms = [](double v) {
            v = std::abs(v);
            const double deg = std::floor(v), min = std::floor((v - deg) * 60);
            const double sec = ((v - deg) * 60 - min) * 60;
            return QList<std::pair<quint32, quint32>>{{quint32(deg), 1}, {quint32(min), 1}, {quint32(std::round(sec * 100)), 100}};
        };
        w.ifd({Writer::asciiField(1, gps->first < 0 ? QStringLiteral("S") : QStringLiteral("N")),
               Writer::rationals(2, dms(gps->first)),
               Writer::asciiField(3, gps->second < 0 ? QStringLiteral("W") : QStringLiteral("E")),
               Writer::rationals(4, dms(gps->second))});
    }
    const QByteArray body = QByteArray("Exif\0\0", 6) + w.out;
    QByteArray seg("\xff\xe1", 2);
    seg += char((body.size() + 2) >> 8);
    seg += char((body.size() + 2) & 0xff);
    return seg + body;
}

} // namespace Exif
