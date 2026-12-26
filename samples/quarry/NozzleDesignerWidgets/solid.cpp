#include "solid.h"

#include <QDataStream>
#include <QDateTime>
#include <QIODevice>

#include <algorithm>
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
    QByteArray b = QStringLiteral("Nozzle Designer: %1").arg(name).toUtf8().left(80);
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

// The solid with its true surfaces (cylinder, cones, and surfaces of revolution for the
// arcs and the bell), not triangles: CAD programs get faces they can measure, fillet and
// cut. Each engine is a solid of its own.
//
// The wall's section is walked once round, clockwise in (x, r): the outside from chamber
// to exit, the exit's rim, the inside back to the chamber, the chamber's rim. Turning a
// piece of it about the axis makes a face; the solid is then always on the same side.
QByteArray step(const Nozzle::Design &d, const std::vector<std::pair<double, double>> &engines, const QString &name)
{
    using Nozzle::Curve;
    using P = std::pair<double, double>;
    QByteArray out;
    int n = 0;
    auto id = [&](const QByteArray &e) {
        ++n;
        out += '#' + QByteArray::number(n) + '=' + e + ";\n";
        return n;
    };
    auto ref = [](int i) { return '#' + QByteArray::number(i); };
    auto num = [](double v) { return QByteArray::number(std::abs(v) < 5e-10 ? 0.0 : v, 'f', 9); };
    auto point = [&](double x, double y, double z) { return id("CARTESIAN_POINT('',(" + num(x) + "," + num(y) + "," + num(z) + "))"); };
    auto dir = [&](double x, double y, double z) { return id("DIRECTION('',(" + num(x) + "," + num(y) + "," + num(z) + "))"); };
    const QByteArray nm = name.toUtf8().replace('\'', ' ');
    const int ctx = id("APPLICATION_CONTEXT('automotive design')");
    id("APPLICATION_PROTOCOL_DEFINITION('international standard','automotive_design',2000," + ref(ctx) + ")");
    const int pctx = id("PRODUCT_CONTEXT(''," + ref(ctx) + ",'mechanical')");
    const int product = id("PRODUCT('" + nm + "','" + nm + "','',(" + ref(pctx) + "))");
    const int pdf = id("PRODUCT_DEFINITION_FORMATION('',''," + ref(product) + ")");
    const int pdctx = id("PRODUCT_DEFINITION_CONTEXT('part definition'," + ref(ctx) + ",'design')");
    const int pd = id("PRODUCT_DEFINITION('design',''," + ref(pdf) + "," + ref(pdctx) + ")");
    const int pds = id("PRODUCT_DEFINITION_SHAPE('',''," + ref(pd) + ")");
    const int mm = id("(LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.))");
    const int radian = id("(NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.))");
    const int sr = id("(NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT())");
    const int unc = id("UNCERTAINTY_MEASURE_WITH_UNIT(LENGTH_MEASURE(1.E-05)," + ref(mm) + ",'distance_accuracy_value','')");
    const int gctx = id("(GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNCERTAINTY_ASSIGNED_CONTEXT((" + ref(unc)
                        + ")) GLOBAL_UNIT_ASSIGNED_CONTEXT((" + ref(mm) + "," + ref(radian) + "," + ref(sr) + ")) REPRESENTATION_CONTEXT('',''))");
    const int xdir = dir(1, 0, 0), back = dir(-1, 0, 0), ydir = dir(0, 1, 0), zdir = dir(0, 0, 1), down = dir(0, 0, -1);

    // The section's curves in millimetres, outside then inside, in the order they're walked.
    std::vector<Curve> outside = d.curves, inside = d.curves;
    for (auto *side : {&outside, &inside})
        for (Curve &c : *side)
            for (P &p : c.pts) p = {p.first * 1000, (p.second + (side == &outside ? d.wall : 0)) * 1000};
    std::reverse(inside.begin(), inside.end());
    for (Curve &c : inside) std::reverse(c.pts.begin(), c.pts.end());

    QByteArray solids;
    for (const auto &[ey, ez] : engines) {
        const double oy = ey, oz = ez;
        auto axisAt = [&](double x, int along) { return id("AXIS2_PLACEMENT_3D(''," + ref(point(x, oy, oz)) + "," + ref(along) + "," + ref(ydir) + ")"); };
        // Where a curve starts or ends: a corner, and the circle it makes.
        struct Ring { P at; int vertex, edge; };
        auto ring = [&](P at) {
            const int v = id("VERTEX_POINT(''," + ref(point(at.first, oy + at.second, oz)) + ")");
            const int c = id("CIRCLE(''," + ref(axisAt(at.first, xdir)) + "," + num(at.second) + ")");
            return Ring{at, v, id("EDGE_CURVE(''," + ref(v) + "," + ref(v) + "," + ref(c) + ",.T.)")};
        };
        auto oriented = [&](int edge, bool along) { return ref(id("ORIENTED_EDGE('',*,*," + ref(edge) + (along ? ",.T.)" : ",.F.)"))); };
        QByteArray faces;
        auto face = [&](const QByteArray &bounds, int surface, bool same) {
            faces += (faces.isEmpty() ? "" : ",") + ref(id("ADVANCED_FACE('',(" + bounds + ")," + ref(surface) + (same ? ",.T.)" : ",.F.)")));
        };
        auto side = [&](const std::vector<Curve> &curves) {
            Ring a = ring(curves.front().pts.front());
            const Ring first = a;
            for (const Curve &c : curves) {
                const Ring b = ring(c.pts.back());
                const P p = c.pts.front(), q = c.pts.back();
                const double dx = q.first - p.first, dr = q.second - p.second, l = std::hypot(dx, dr);
                int curve = 0, surface = 0;
                bool same = true;
                if (c.kind == Curve::Line) {
                    curve = id("LINE(''," + ref(point(p.first, oy + p.second, oz)) + "," + ref(id("VECTOR(''," + ref(dir(dx / l, dr / l, 0)) + ",1.)")) + ")");
                    // Its normal points away from the axis: out of the metal outside, into it inside.
                    same = dx > 0;
                    if (std::abs(dr) < 1e-9 * l)
                        surface = id("CYLINDRICAL_SURFACE(''," + ref(axisAt(p.first, xdir)) + "," + num(p.second) + ")");
                    else // a cone's axis points to where it's wider
                        surface = id("CONICAL_SURFACE(''," + ref(axisAt(p.first, dx * dr > 0 ? xdir : back)) + "," + num(p.second) + ","
                                     + num(std::atan(std::abs(dr / dx))) + ")");
                } else {
                    if (c.kind == Curve::Arc) {
                        const P m = c.pts[1];
                        const double u = p.first - m.first, w = p.second - m.second, r = std::hypot(u, w);
                        const bool ccw = u * (q.second - m.second) - w * (q.first - m.first) > 0;
                        curve = id("CIRCLE(''," + ref(id("AXIS2_PLACEMENT_3D(''," + ref(point(m.first, oy + m.second, oz)) + "," + ref(ccw ? zdir : down) + ","
                                                          + ref(dir(u / r, w / r, 0)) + ")")) + "," + num(r) + ")");
                    } else {
                        QByteArray poles;
                        for (const P &k : c.pts) poles += (poles.isEmpty() ? "" : ",") + ref(point(k.first, oy + k.second, oz));
                        curve = id("B_SPLINE_CURVE_WITH_KNOTS('',2,(" + poles + "),.UNSPECIFIED.,.F.,.F.,(3,3),(0.,1.),.UNSPECIFIED.)");
                    }
                    const int axis = id("AXIS1_PLACEMENT(''," + ref(point(0, oy, oz)) + "," + ref(xdir) + ")");
                    surface = id("SURFACE_OF_REVOLUTION(''," + ref(curve) + "," + ref(axis) + ")");
                }
                const int seam = id("EDGE_CURVE(''," + ref(a.vertex) + "," + ref(b.vertex) + "," + ref(curve) + ",.T.)");
                const QByteArray loop = oriented(a.edge, true) + "," + oriented(seam, true) + "," + oriented(b.edge, false) + "," + oriented(seam, false);
                face(ref(id("FACE_OUTER_BOUND(''," + ref(id("EDGE_LOOP('',(" + loop + "))")) + ",.T.)")), surface, same);
                a = b;
            }
            return std::pair{first, a};
        };
        const auto [chamberOut, exitOut] = side(outside);
        const auto [exitIn, chamberIn] = side(inside);
        auto rim = [&](const Ring &outer, const Ring &inner, bool exit) {
            const int o = id("FACE_OUTER_BOUND(''," + ref(id("EDGE_LOOP('',(" + oriented(outer.edge, exit) + "))")) + ",.T.)");
            const int i = id("FACE_BOUND(''," + ref(id("EDGE_LOOP('',(" + oriented(inner.edge, !exit) + "))")) + ",.T.)");
            face(ref(o) + "," + ref(i), id("PLANE(''," + ref(axisAt(outer.at.first, exit ? xdir : back)) + ")"), true);
        };
        rim(exitOut, exitIn, true);
        rim(chamberOut, chamberIn, false);
        const int shell = id("CLOSED_SHELL('',(" + faces + "))");
        solids += "," + ref(id("MANIFOLD_SOLID_BREP('" + nm + "'," + ref(shell) + ")"));
    }
    const int origin = id("AXIS2_PLACEMENT_3D(''," + ref(point(0, 0, 0)) + "," + ref(zdir) + "," + ref(xdir) + ")");
    const int rep = id("ADVANCED_BREP_SHAPE_REPRESENTATION('" + nm + "',(" + ref(origin) + solids + ")," + ref(gctx) + ")");
    id("SHAPE_DEFINITION_REPRESENTATION(" + ref(pds) + "," + ref(rep) + ")");
    return "ISO-10303-21;\nHEADER;\nFILE_DESCRIPTION(('Nozzle Designer'),'2;1');\nFILE_NAME('" + nm + ".step','"
           + QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss")).toLatin1()
           + "',(''),(''),'Nozzle Designer','','');\nFILE_SCHEMA(('AUTOMOTIVE_DESIGN'));\nENDSEC;\nDATA;\n" + out
           + "ENDSEC;\nEND-ISO-10303-21;\n";
}

} // namespace Solid
