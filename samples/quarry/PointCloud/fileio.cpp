#include "fileio.h"

#include <QByteArrayView>
#include <QDataStream>
#include <QFileInfo>
#include <QIODevice>
#include <QList>
#include <QObject>
#include <QtEndian>

#include <cmath>
#include <cstring>

namespace FileIO {

namespace {

QString tr(const char *s) { return QObject::tr(s); }

quint8 channel(double v, bool unit) { return quint8(std::clamp(unit ? v * 255 : v, 0.0, 255.0)); }

// ---- PLY ----

struct Property
{
    QByteArray name, type, countType; // countType: set for a list
};

struct Element
{
    QByteArray name;
    qint64 count = 0;
    QList<Property> props;
};

int typeSize(const QByteArray &t)
{
    if (t == "char" || t == "uchar" || t == "int8" || t == "uint8") return 1;
    if (t == "short" || t == "ushort" || t == "int16" || t == "uint16") return 2;
    if (t == "int" || t == "uint" || t == "float" || t == "int32" || t == "uint32" || t == "float32") return 4;
    if (t == "double" || t == "float64") return 8;
    return 0;
}

double readBinary(const char *p, const QByteArray &t, bool big)
{
    auto get = [&](auto v) {
        std::memcpy(&v, p, sizeof v);
        if (big) v = qFromBigEndian(v);
        return v;
    };
    if (t == "char" || t == "int8") return double(qint8(*p));
    if (t == "uchar" || t == "uint8") return double(quint8(*p));
    if (t == "short" || t == "int16") return get(qint16());
    if (t == "ushort" || t == "uint16") return get(quint16());
    if (t == "int" || t == "int32") return get(qint32());
    if (t == "uint" || t == "uint32") return get(quint32());
    if (t == "float" || t == "float32") { quint32 b = get(quint32()); float f; std::memcpy(&f, &b, 4); return f; }
    if (t == "double" || t == "float64") { quint64 b = get(quint64()); double d; std::memcpy(&d, &b, 8); return d; }
    return 0;
}

bool ply(const QByteArray &bytes, Cloud &c, QString *error)
{
    const qsizetype end = bytes.indexOf("end_header");
    if (!bytes.startsWith("ply") || end < 0) { *error = tr("not a PLY file"); return false; }
    qsizetype at = bytes.indexOf('\n', end);
    at = at < 0 ? bytes.size() : at + 1;
    QByteArray format;
    QList<Element> elements;
    for (const QByteArray &raw : bytes.left(end).split('\n')) {
        const QList<QByteArray> w = raw.simplified().split(' ');
        if (w.value(0) == "format") format = w.value(1);
        else if (w.value(0) == "element") elements << Element{w.value(1), w.value(2).toLongLong(), {}};
        else if (w.value(0) == "property" && !elements.isEmpty()) {
            if (w.value(1) == "list") elements.last().props << Property{w.value(4), w.value(3), w.value(2)};
            else elements.last().props << Property{w.value(2), w.value(1), {}};
        }
    }
    const bool ascii = format == "ascii", big = format == "binary_big_endian";
    QList<QByteArray> lines;
    qsizetype line = 0;
    if (ascii) lines = bytes.mid(at).split('\n');
    for (const Element &e : std::as_const(elements)) {
        const bool vertex = e.name == "vertex";
        int ix = -1, iy = -1, iz = -1, ir = -1, ig = -1, ib = -1;
        bool unitColour = false;
        for (int k = 0; k < e.props.size(); ++k) {
            const QByteArray &n = e.props[k].name;
            if (n == "x") ix = k; else if (n == "y") iy = k; else if (n == "z") iz = k;
            else if (n == "red" || n == "r" || n == "diffuse_red") { ir = k; unitColour = e.props[k].type.startsWith("float") || e.props[k].type == "double"; }
            else if (n == "green" || n == "g" || n == "diffuse_green") ig = k;
            else if (n == "blue" || n == "b" || n == "diffuse_blue") ib = k;
        }
        const bool colours = ir >= 0 && ig >= 0 && ib >= 0;
        std::vector<double> v(e.props.size());
        for (qint64 n = 0; n < e.count; ++n) {
            if (ascii) {
                while (line < lines.size() && lines[line].trimmed().isEmpty()) ++line;
                if (line >= lines.size()) break;
                const QList<QByteArray> w = lines[line++].simplified().split(' ');
                qsizetype q = 0;
                for (int k = 0; k < e.props.size(); ++k) {
                    if (!e.props[k].countType.isEmpty()) { q += w.value(q).toLongLong() + 1; continue; }
                    v[k] = w.value(q++).toDouble();
                }
            } else {
                for (int k = 0; k < e.props.size(); ++k) {
                    const Property &p = e.props[k];
                    if (!p.countType.isEmpty()) {
                        const int cs = typeSize(p.countType), es = typeSize(p.type);
                        if (!cs || !es || at + cs > bytes.size()) { *error = tr("the PLY file is cut short"); return false; }
                        const qint64 m = qint64(readBinary(bytes.constData() + at, p.countType, big));
                        at += cs + m * es;
                        continue;
                    }
                    const int s = typeSize(p.type);
                    if (!s || at + s > bytes.size()) { *error = tr("the PLY file is cut short"); return false; }
                    v[k] = readBinary(bytes.constData() + at, p.type, big);
                    at += s;
                }
            }
            if (vertex && ix >= 0 && iy >= 0 && iz >= 0) {
                c.pos.push_back({float(v[ix]), float(v[iy]), float(v[iz])});
                if (colours) c.col.push_back({channel(v[ir], unitColour), channel(v[ig], unitColour), channel(v[ib], unitColour), 255});
            }
        }
    }
    return true;
}

// ---- Text: XYZ, TXT, CSV, PTS, ASC; OBJ ----

bool text(const QByteArray &bytes, bool objFile, Cloud &c)
{
    for (QByteArray l : bytes.split('\n')) {
        l = l.trimmed();
        if (objFile) {
            if (!l.startsWith("v ")) continue;
            l = l.mid(2);
        }
        for (char &ch : l) if (ch == ',' || ch == ';' || ch == '\t') ch = ' ';
        const QList<QByteArray> w = l.simplified().split(' ');
        if (w.size() < 3) continue;
        std::vector<double> v;
        bool ok = true;
        for (const QByteArray &x : w) {
            bool good;
            v.push_back(x.toDouble(&good));
            if (!good) { ok = false; break; }
        }
        if (!ok) continue; // a header line
        c.pos.push_back({float(v[0]), float(v[1]), float(v[2])});
        // Colours: OBJ's v x y z r g b (0–1); in text, the last three of 6 or 7 columns.
        const qsizetype at = objFile ? 3 : (v.size() >= 7 ? 4 : v.size() == 6 ? 3 : -1);
        if (at >= 0 && qsizetype(v.size()) >= at + 3) {
            const bool unit = v[at] <= 1 && v[at + 1] <= 1 && v[at + 2] <= 1;
            c.col.push_back({channel(v[at], unit), channel(v[at + 1], unit), channel(v[at + 2], unit), 255});
        }
    }
    return true;
}

// ---- PCD ----

bool pcd(const QByteArray &bytes, Cloud &c, QString *error)
{
    QList<QByteArray> fields, type;
    QList<int> size, count;
    qint64 points = 0;
    QByteArray data;
    qsizetype at = 0;
    while (at < bytes.size()) {
        qsizetype e = bytes.indexOf('\n', at);
        if (e < 0) e = bytes.size();
        const QList<QByteArray> w = bytes.mid(at, e - at).simplified().split(' ');
        at = e + 1;
        const QByteArray k = w.value(0);
        if (k == "FIELDS") fields = w.mid(1);
        else if (k == "SIZE") for (const auto &s : w.mid(1)) size << s.toInt();
        else if (k == "TYPE") type = w.mid(1);
        else if (k == "COUNT") for (const auto &s : w.mid(1)) count << s.toInt();
        else if (k == "POINTS") points = w.value(1).toLongLong();
        else if (k == "DATA") { data = w.value(1); break; }
    }
    if (count.size() != fields.size()) count = QList<int>(fields.size(), 1);
    const qsizetype x = fields.indexOf("x"), y = fields.indexOf("y"), z = fields.indexOf("z");
    qsizetype rgb = fields.indexOf("rgb");
    if (rgb < 0) rgb = fields.indexOf("rgba");
    if (x < 0 || y < 0 || z < 0) { *error = tr("the PCD file has no x y z"); return false; }
    auto colour = [](quint32 bits) { return Rgba{quint8(bits >> 16), quint8(bits >> 8), quint8(bits), 255}; };
    if (data == "ascii") {
        for (const QByteArray &l : bytes.mid(at).split('\n')) {
            const QList<QByteArray> w = l.simplified().split(' ');
            if (w.size() < fields.size()) continue;
            bool a, b, cc;
            const V3 p{w[x].toFloat(&a), w[y].toFloat(&b), w[z].toFloat(&cc)};
            if (!a || !b || !cc || !std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2])) continue;
            c.pos.push_back(p);
            if (rgb >= 0) {
                quint32 bits;
                if (type.value(rgb) == "F") { const float f = w[rgb].toFloat(); std::memcpy(&bits, &f, 4); }
                else bits = w[rgb].toUInt();
                c.col.push_back(colour(bits));
            }
        }
    } else if (data == "binary") {
        if (size.size() != fields.size() || type.size() != fields.size()) { *error = tr("the PCD header is incomplete"); return false; }
        QList<int> offs;
        int row = 0;
        for (int k = 0; k < fields.size(); ++k) { offs << row; row += size[k] * count[k]; }
        auto read = [&](const char *r, qsizetype k) -> float {
            const char *p = r + offs[k];
            const QByteArray t = type[k];
            if (t == "F" && size[k] == 4) { float f; std::memcpy(&f, p, 4); return f; }
            if (t == "F" && size[k] == 8) { double d; std::memcpy(&d, p, 8); return float(d); }
            if (t == "I" && size[k] == 4) { qint32 v; std::memcpy(&v, p, 4); return float(v); }
            if (t == "U" && size[k] == 4) { quint32 v; std::memcpy(&v, p, 4); return float(v); }
            if (t == "I" && size[k] == 2) { qint16 v; std::memcpy(&v, p, 2); return float(v); }
            if (t == "U" && size[k] == 2) { quint16 v; std::memcpy(&v, p, 2); return float(v); }
            return NAN;
        };
        for (qint64 n = 0; n < points && at + row <= bytes.size(); ++n, at += row) {
            const char *r = bytes.constData() + at;
            const V3 p{read(r, x), read(r, y), read(r, z)};
            if (!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2])) continue;
            c.pos.push_back(p);
            if (rgb >= 0) { quint32 bits; std::memcpy(&bits, r + offs[rgb], 4); c.col.push_back(colour(bits)); }
        }
    } else {
        *error = tr("PCD data “%1” isn't read (ascii and binary are)").arg(QString::fromLatin1(data));
        return false;
    }
    return true;
}

// ---- LAS ----

bool las(const QByteArray &bytes, Cloud &c, QString *error)
{
    const char *b = bytes.constData();
    if (bytes.size() < 227 || !bytes.startsWith("LASF")) { *error = tr("not a LAS file"); return false; }
    auto u16 = [&](qsizetype o) { return qFromLittleEndian<quint16>(b + o); };
    auto u32 = [&](qsizetype o) { return qFromLittleEndian<quint32>(b + o); };
    auto f64 = [&](qsizetype o) { double d; std::memcpy(&d, b + o, 8); return d; };
    const int minor = quint8(b[25]);
    const qsizetype offset = u32(96);
    const int format = quint8(b[104]) & 0x3f;
    if (quint8(b[104]) & 0x80) { *error = tr("this LAS file's points are compressed (LAZ)"); return false; }
    const qsizetype len = u16(105);
    quint64 n = u32(107);
    if (minor >= 4 && bytes.size() >= 255) n = std::max(n, qFromLittleEndian<quint64>(b + 247));
    const double scale[3] = {f64(131), f64(139), f64(147)}, off[3] = {f64(155), f64(163), f64(171)}, mn[3] = {f64(187), f64(203), f64(219)};
    const int colourAt = format == 2 ? 20 : (format == 3 || format == 5) ? 28 : (format == 7 || format == 8 || format == 10) ? 30 : -1;
    std::vector<std::array<quint16, 3>> raw;
    for (quint64 k = 0; k < n; ++k) {
        const qsizetype o = offset + qsizetype(k) * len;
        if (o + len > bytes.size() || len < 12) break;
        V3 p;
        for (int d = 0; d < 3; ++d) p[d] = float(qFromLittleEndian<qint32>(b + o + 4 * d) * scale[d] + off[d] - mn[d]);
        c.pos.push_back(p);
        if (colourAt >= 0 && colourAt + 6 <= len) raw.push_back({u16(o + colourAt), u16(o + colourAt + 2), u16(o + colourAt + 4)});
    }
    // 16-bit colours in most files (8-bit values scaled up), plain 8-bit in some.
    bool wide = false;
    for (const auto &v : raw) wide = wide || v[0] > 255 || v[1] > 255 || v[2] > 255;
    for (const auto &v : raw)
        c.col.push_back(wide ? Rgba{quint8(v[0] >> 8), quint8(v[1] >> 8), quint8(v[2] >> 8), 255} : Rgba{quint8(v[0]), quint8(v[1]), quint8(v[2]), 255});
    return true;
}

} // namespace

bool load(const QByteArray &bytes, const QString &name, Cloud &out, QString *error)
{
    const QString ext = QFileInfo(name).suffix().toLower();
    Cloud c;
    bool ok;
    if (ext == QLatin1String("laz")) { *error = tr("LAZ files are compressed: save it as LAS (uncompressed) first"); return false; }
    if (ext == QLatin1String("pcd")) ok = pcd(bytes, c, error);
    else if (ext == QLatin1String("las")) ok = las(bytes, c, error);
    else if (ext == QLatin1String("ply") || bytes.startsWith("ply")) ok = ply(bytes, c, error);
    else ok = text(bytes, ext == QLatin1String("obj"), c);
    if (!ok) return false;
    if (c.col.size() != c.pos.size()) c.col.clear();
    if (c.empty()) { *error = tr("no points in the file"); return false; }
    out = std::move(c);
    return true;
}

QByteArray stl(const Mesh &m)
{
    QByteArray b(80, ' ');
    b.replace(0, 26, "Point Cloud Studio (Qt)  ");
    QDataStream s(&b, QIODevice::Append);
    s.setByteOrder(QDataStream::LittleEndian);
    s.setFloatingPointPrecision(QDataStream::SinglePrecision);
    s << quint32(m.idx.size() / 3);
    for (size_t t = 0; t < m.idx.size(); t += 3) {
        const V3 a = m.pos[m.idx[t]], bb = m.pos[m.idx[t + 1]], c = m.pos[m.idx[t + 2]];
        const V3 n = normalized(cross(bb - a, c - a));
        for (const V3 &v : {n, a, bb, c}) s << v[0] << v[1] << v[2];
        s << quint16(0);
    }
    return b;
}

QByteArray obj(const Mesh &m)
{
    QByteArray b = "# Point Cloud Studio (Qt)\n";
    const bool colours = m.col.size() == m.pos.size();
    for (size_t i = 0; i < m.pos.size(); ++i) {
        b += "v " + QByteArray::number(m.pos[i][0], 'g', 7) + ' ' + QByteArray::number(m.pos[i][1], 'g', 7) + ' ' + QByteArray::number(m.pos[i][2], 'g', 7);
        if (colours)
            for (int k = 0; k < 3; ++k) b += ' ' + QByteArray::number(m.col[i][k] / 255.0, 'g', 4);
        b += '\n';
    }
    for (size_t t = 0; t < m.idx.size(); t += 3)
        b += "f " + QByteArray::number(m.idx[t] + 1) + ' ' + QByteArray::number(m.idx[t + 1] + 1) + ' ' + QByteArray::number(m.idx[t + 2] + 1) + '\n';
    return b;
}

namespace {
QByteArray plyOf(const std::vector<V3> &pos, const std::vector<Rgba> &col, const std::vector<quint32> &idx)
{
    const bool colours = col.size() == pos.size() && !pos.empty();
    QByteArray b = "ply\nformat binary_little_endian 1.0\ncomment Point Cloud Studio (Qt)\nelement vertex " + QByteArray::number(qulonglong(pos.size()))
                   + "\nproperty float x\nproperty float y\nproperty float z\n";
    if (colours) b += "property uchar red\nproperty uchar green\nproperty uchar blue\n";
    if (!idx.empty()) b += "element face " + QByteArray::number(qulonglong(idx.size() / 3)) + "\nproperty list uchar int vertex_indices\n";
    b += "end_header\n";
    QDataStream s(&b, QIODevice::Append);
    s.setByteOrder(QDataStream::LittleEndian);
    s.setFloatingPointPrecision(QDataStream::SinglePrecision);
    for (size_t i = 0; i < pos.size(); ++i) {
        s << pos[i][0] << pos[i][1] << pos[i][2];
        if (colours) s << col[i][0] << col[i][1] << col[i][2];
    }
    for (size_t t = 0; t < idx.size(); t += 3)
        s << quint8(3) << qint32(idx[t]) << qint32(idx[t + 1]) << qint32(idx[t + 2]);
    return b;
}
} // namespace

QByteArray ply(const Mesh &m) { return plyOf(m.pos, m.col, m.idx); }
QByteArray ply(const Cloud &c) { return plyOf(c.pos, c.col, {}); }

} // namespace FileIO
