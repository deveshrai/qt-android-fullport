#include "solid.h"

#include <QDataStream>
#include <QDateTime>
#include <QIODevice>

#include <cmath>

namespace Solid {

namespace {
const double Tau = 6.283185307179586;
}

void Mesh::append(const Mesh &o, std::array<double, 3> d)
{
    const quint32 base = quint32(v.size());
    for (const auto &p : o.v) v.push_back({p[0] + d[0], p[1] + d[1], p[2] + d[2]});
    for (const auto &tr : o.t) t.push_back({tr[0] + base, tr[1] + base, tr[2] + base});
}

Mesh revolve(const std::vector<std::pair<double, double>> &contour, double wall, int segments)
{
    Mesh m;
    const size_t n = contour.size();
    const int s = std::max(segments, 8);
    auto ring = [&](double x, double r) {
        std::vector<quint32> ids;
        for (int k = 0; k < s; ++k) {
            const double a = Tau * k / s;
            m.v.push_back({x * 1000, r * std::cos(a) * 1000, r * std::sin(a) * 1000});
            ids.push_back(quint32(m.v.size() - 1));
        }
        return ids;
    };
    std::vector<std::vector<quint32>> inner, outer;
    for (const auto &[x, r] : contour) inner.push_back(ring(x, r));
    for (const auto &[x, r] : contour) outer.push_back(ring(x, r + wall));
    auto quad = [&](quint32 a, quint32 b, quint32 c, quint32 d) {
        m.t.push_back({a, b, c});
        m.t.push_back({a, c, d});
    };
    for (size_t i = 0; i + 1 < n; ++i)
        for (int k = 0; k < s; ++k) {
            const int k2 = (k + 1) % s;
            // Outer faces outwards, inner inwards (towards the axis).
            quad(outer[i][k], outer[i][k2], outer[i + 1][k2], outer[i + 1][k]);
            quad(inner[i][k], inner[i + 1][k], inner[i + 1][k2], inner[i][k2]);
        }
    for (int k = 0; k < s; ++k) { // the two annular ends
        const int k2 = (k + 1) % s;
        quad(inner[0][k], inner[0][k2], outer[0][k2], outer[0][k]);
        quad(inner[n - 1][k], outer[n - 1][k], outer[n - 1][k2], inner[n - 1][k2]);
    }
    return m;
}

std::vector<std::pair<double, double>> cluster(int count, double pitch)
{
    const double Pi = Tau / 2;
    std::vector<std::pair<double, double>> out;
    if (count <= 1) return {{0, 0}};
    if (count <= 7) { // a ring whose neighbours are `pitch` apart
        const double r = pitch / (2 * std::sin(Pi / count));
        for (int k = 0; k < count; ++k) out.push_back({r * std::cos(Tau * k / count), r * std::sin(Tau * k / count)});
        return out;
    }
    const int ring = count - 1; // a ring around a centre one
    const double r = std::max(pitch / (2 * std::sin(Pi / ring)), pitch);
    out.push_back({0, 0});
    for (int k = 0; k < ring; ++k) out.push_back({r * std::cos(Tau * k / ring), r * std::sin(Tau * k / ring)});
    return out;
}

namespace {
std::array<double, 3> normal(std::array<double, 3> a, std::array<double, 3> b, std::array<double, 3> c)
{
    const double u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, w[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    std::array<double, 3> n{u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
    const double l = std::max(std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]), 1e-12);
    return {n[0] / l, n[1] / l, n[2] / l};
}
} // namespace

QByteArray stl(const Mesh &m, const QString &name)
{
    QByteArray b = QStringLiteral("Nozzle Designer (Qt): %1").arg(name).toUtf8().left(80);
    b.append(80 - b.size(), ' ');
    QDataStream s(&b, QIODevice::Append);
    s.setByteOrder(QDataStream::LittleEndian);
    s.setFloatingPointPrecision(QDataStream::SinglePrecision);
    s << quint32(m.t.size());
    for (const auto &t : m.t) {
        const auto a = m.v[t[0]], bb = m.v[t[1]], c = m.v[t[2]];
        for (const auto &p : {normal(a, bb, c), a, bb, c}) s << float(p[0]) << float(p[1]) << float(p[2]);
        s << quint16(0);
    }
    return b;
}

QByteArray step(const Mesh &m, const QString &name)
{
    QByteArray out;
    int n = 0;
    auto id = [&](const QByteArray &e) {
        ++n;
        out += '#' + QByteArray::number(n) + '=' + e + ";\n";
        return n;
    };
    auto ref = [](int i) { return '#' + QByteArray::number(i); };
    const QByteArray nm = name.toUtf8().replace('\'', ' ');
    const int ctx = id("APPLICATION_CONTEXT('automotive design')");
    id("APPLICATION_PROTOCOL_DEFINITION('international standard','automotive_design',2000," + ref(ctx) + ")");
    const int pctx = id("PRODUCT_CONTEXT(''," + ref(ctx) + ",'mechanical')");
    const int product = id("PRODUCT('" + nm + "','" + nm + "','',(" + ref(pctx) + "))");
    const int pdf = id("PRODUCT_DEFINITION_FORMATION(''," + QByteArray("''") + "," + ref(product) + ")");
    const int pdctx = id("PRODUCT_DEFINITION_CONTEXT('part definition'," + ref(ctx) + ",'design')");
    const int pd = id("PRODUCT_DEFINITION('design',''," + ref(pdf) + "," + ref(pdctx) + ")");
    const int pds = id("PRODUCT_DEFINITION_SHAPE(''," + QByteArray("''") + "," + ref(pd) + ")");
    const int mm = id("(LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.))");
    const int rad = id("(NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.))");
    const int sr = id("(NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT())");
    const int unc = id("UNCERTAINTY_MEASURE_WITH_UNIT(LENGTH_MEASURE(1.E-03)," + ref(mm) + ",'distance_accuracy_value','')");
    const int gctx = id("(GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNCERTAINTY_ASSIGNED_CONTEXT((" + ref(unc)
                        + ")) GLOBAL_UNIT_ASSIGNED_CONTEXT((" + ref(mm) + "," + ref(rad) + "," + ref(sr) + ")) REPRESENTATION_CONTEXT('',''))");
    std::vector<int> pts;
    pts.reserve(m.v.size());
    for (const auto &p : m.v)
        pts.push_back(id("CARTESIAN_POINT('',(" + QByteArray::number(p[0], 'f', 4) + "," + QByteArray::number(p[1], 'f', 4) + ","
                         + QByteArray::number(p[2], 'f', 4) + "))"));
    QByteArray list;
    for (const auto &t : m.t) {
        const int lp = id("POLY_LOOP('',(" + ref(pts[t[0]]) + "," + ref(pts[t[1]]) + "," + ref(pts[t[2]]) + "))");
        const int bnd = id("FACE_OUTER_BOUND(''," + ref(lp) + ",.T.)");
        const int face = id("FACE('',(" + ref(bnd) + "))");
        list += (list.isEmpty() ? "" : ",") + ref(face);
    }
    const int shell = id("CLOSED_SHELL('',(" + list + "))");
    const int brep = id("FACETED_BREP('" + nm + "'," + ref(shell) + ")");
    const int origin = id("CARTESIAN_POINT('',(0.,0.,0.))");
    const int zdir = id("DIRECTION('',(0.,0.,1.))");
    const int xdir = id("DIRECTION('',(1.,0.,0.))");
    const int axis = id("AXIS2_PLACEMENT_3D(''," + ref(origin) + "," + ref(zdir) + "," + ref(xdir) + ")");
    const int rep = id("FACETED_BREP_SHAPE_REPRESENTATION('" + nm + "',(" + ref(axis) + "," + ref(brep) + ")," + ref(gctx) + ")");
    id("SHAPE_DEFINITION_REPRESENTATION(" + ref(pds) + "," + ref(rep) + ")");
    return "ISO-10303-21;\nHEADER;\nFILE_DESCRIPTION(('Nozzle Designer (Qt)'),'2;1');\nFILE_NAME('" + nm + ".step','"
           + QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss")).toLatin1()
           + "',(''),(''),'Nozzle Designer (Qt)','','');\nFILE_SCHEMA(('AUTOMOTIVE_DESIGN'));\nENDSEC;\nDATA;\n" + out
           + "ENDSEC;\nEND-ISO-10303-21;\n";
}

} // namespace Solid
