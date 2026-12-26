#include "designer.h"

#include "geom.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QLocale>

#include <cmath>
#include <cstring>

namespace {

Designer *s_instance = nullptr;

QString group(double v, int decimals) { return QLocale(QLocale::English).toString(v, 'f', decimals); }
QString kn(double newtons) { return group(newtons / 1000, 1); }
QString mm(double metres) { return group(metres * 1000, 1); }

QVariantMap reading(const QString &label, const QString &value, const QString &unit = {}, bool warn = false)
{
    return {{QStringLiteral("label"), label}, {QStringLiteral("value"), value}, {QStringLiteral("unit"), unit}, {QStringLiteral("warn"), warn}};
}

float packColour(quint8 r, quint8 g, quint8 b) { const quint8 c[4] = {r, g, b, 255}; float f; std::memcpy(&f, c, 4); return f; }

} // namespace

Designer::Designer(QObject *parent) : QObject(parent)
{
    s_instance = this;
    connect(this, &Designer::inputsChanged, this, &Designer::update);
    update();
}

Designer *Designer::instance() { return s_instance; }

QStringList Designer::propellants() const
{
    QStringList r;
    for (const auto &p : Nozzle::Propellants) r << QString::fromUtf8(p.name);
    return r;
}

QStringList Designer::materials() const
{
    QStringList r;
    for (const auto &m : Nozzle::Materials) r << QString::fromUtf8(m.name);
    return r;
}

void Designer::setView(SceneView *v)
{
    if (v == m_view) return;
    m_view = v;
    emit viewChanged();
    show3d();
}

void Designer::update()
{
    Nozzle::Inputs in;
    in.propellant = m_propellant;
    in.pc = m_pc;
    in.contraction = m_contraction;
    in.lstar = m_lstar;
    in.thrust = m_sizeMode == 0 ? std::optional<double>(m_thrust) : std::nullopt;
    in.throat = m_sizeMode == 1 ? std::optional<double>(m_throat) : std::nullopt;
    in.altitude = m_altitude;
    in.eps = m_expMode == 1 ? std::optional<double>(m_eps) : std::nullopt;
    in.bell = m_contour == 0;
    in.material = m_material;
    in.safety = m_safety;
    const Nozzle::Design d = m_design = Nozzle::design(in);
    m_propellantInfo = tr("γ %1 · Tc %2 K · M %3 g/mol · c* %4\u00a0m/s").arg(d.p.gamma).arg(group(d.p.tc, 0)).arg(d.p.molar).arg(group(d.cstar, 0));
    const double isp = d.isp(d.cf), ispSl = d.isp(d.cfSl), ispVac = d.isp(d.cfVac);
    m_summary = tr("%1 kN at %2 km · Isp %3 s · ε %4 · %5").arg(group(d.thrust / 1000, 1), QString::number(m_altitude, 'f', 1), group(isp, 0),
                                                                QString::number(d.eps, 'f', 1), QString::fromUtf8(d.p.name));
    const bool sep = d.separatesAtSeaLevel() || d.cfSl <= 0;
    m_performance = {
        reading(tr("Thrust at the design altitude"), kn(d.thrust), tr("kN")),
        sep ? reading(tr("Thrust at sea level"), tr("separates"), {}, true) : reading(tr("Thrust at sea level"), kn(d.thrustAt(d.cfSl)), tr("kN")),
        reading(tr("Thrust in vacuum"), kn(d.thrustAt(d.cfVac)), tr("kN")),
        reading(tr("Isp at the design altitude"), group(isp, 1), tr("s")),
        sep ? reading(tr("Isp at sea level"), tr("separates"), {}, true) : reading(tr("Isp at sea level"), group(ispSl, 1), tr("s")),
        reading(tr("Isp in vacuum"), group(ispVac, 1), tr("s")),
        reading(tr("Thrust coefficient CF"), QString::number(d.cf, 'f', 3)),
        reading(tr("Characteristic velocity c*"), group(d.cstar, 0), tr("m/s")),
        reading(tr("Propellant flow"), QString::number(d.mdot, 'f', 3), tr("kg/s")),
        reading(tr("Exhaust velocity"), group(d.ve, 0), tr("m/s")),
        reading(tr("Exit Mach number"), QString::number(d.me, 'f', 2)),
        reading(tr("Exit pressure"), QString::number(d.pe / 1e5, 'f', 3), tr("bar")),
        reading(tr("Exit temperature"), group(d.te, 0), tr("K")),
    };
    m_geometry = {
        reading(tr("Throat diameter"), mm(2 * d.rt), tr("mm")),
        reading(tr("Exit diameter"), mm(2 * d.re), tr("mm")),
        reading(tr("Chamber diameter"), mm(2 * d.rc), tr("mm")),
        reading(tr("Expansion ratio"), QString::number(d.eps, 'f', 1), {}, d.epsCapped),
        reading(tr("Length overall"), mm(d.length), tr("mm")),
        reading(tr("Throat from the injector"), mm(d.xThroat), tr("mm")),
    };
    if (m_contour == 0) {
        const auto [n, e] = Nozzle::raoAngles(d.eps);
        m_geometry << reading(tr("Bell angles θn / θe"), QStringLiteral("%1 / %2").arg(n, 0, 'f', 1).arg(e, 0, 'f', 1), QStringLiteral("°"));
    }
    const int count = std::clamp(m_cluster, 1, 9);
    double envelope = 0;
    for (const auto &[y, z] : engines()) envelope = std::max(envelope, std::hypot(y, z));
    envelope = envelope * 2 + 2 * (d.re + d.wall) * 1000;
    m_structure = {
        reading(tr("Material"), QString::fromUtf8(d.material.name).section(QLatin1Char(' '), 0, 0)),
        reading(tr("Wall thickness"), QString::number(d.wall * 1000, 'f', 2), tr("mm")),
        reading(tr("Hoop stress at the chamber"), group(d.stress, 0), tr("MPa"), d.stress > d.material.strength),
        reading(tr("Allowable stress"), group(d.material.strength, 0), tr("MPa")),
        reading(tr("Mass of one nozzle"), QString::number(d.mass, 'f', 2), tr("kg")),
        reading(tr("Engines in the cluster"), QString::number(count)),
        reading(tr("Cluster thrust (design)"), kn(d.thrust * count), tr("kN")),
        reading(tr("Cluster propellant flow"), QString::number(d.mdot * count, 'f', 2), tr("kg/s")),
        reading(tr("Cluster across"), group(envelope, 0), tr("mm")),
    };
    QStringList warn;
    if (d.separatesAtSeaLevel())
        warn << tr("At sea level the exhaust would separate from the wall (exit pressure below 0.4 of the air's): fine for an upper stage, not for one that starts on the ground.");
    if (d.epsCapped)
        warn << tr("The best expansion at this altitude is past 300: the ratio is held at 300 (a longer nozzle gains little more).");
    if (d.pe > 3 * d.pa && d.pa > 1)
        warn << tr("Under-expanded: the exhaust leaves at %1 times the ambient pressure, wasting thrust; a larger expansion ratio would help.").arg(d.pe / d.pa, 0, 'f', 1);
    m_warning = warn.join(QStringLiteral("\n\n"));
    emit designChanged();
    show3d();
}

std::vector<std::pair<double, double>> Designer::engines() const
{
    return Solid::cluster(std::clamp(m_cluster, 1, 9), 2 * (m_design.re + m_design.wall) * 1000 + m_spacing);
}

QString Designer::monoFont() const { return QFontDatabase::systemFont(QFontDatabase::FixedFont).family(); }

Solid::Mesh Designer::clusterMesh(int segments, int points) const
{
    // Fewer contour points for the preview: every n-th, keeping the ends.
    const auto &c = m_design.contour;
    const size_t step = std::max<size_t>(1, c.size() / size_t(std::max(points, 2)));
    std::vector<std::pair<double, double>> pts;
    for (size_t i = 0; i < c.size(); i += step) pts.push_back(c[i]);
    if (pts.back() != c.back()) pts.push_back(c.back());
    const Solid::Mesh one = Solid::revolve(pts, m_design.wall, segments);
    Solid::Mesh all;
    for (const auto &[y, z] : engines()) all.append(one, {0, y, z});
    return all;
}

void Designer::show3d()
{
    if (!m_view) return;
    const Solid::Mesh m = clusterMesh(64, 120);
    auto s = std::make_shared<Scene>();
    s->revision = ++m_revision;
    std::vector<V3> pos;
    pos.reserve(m.v.size());
    for (const auto &p : m.v) pos.push_back({float(p[0]), float(p[1]), float(p[2])});
    // Smooth normals, from the triangles round each vertex.
    std::vector<V3> nrm(pos.size(), V3{0, 0, 0});
    for (const auto &t : m.t) {
        const V3 a = pos[t[0]], b = pos[t[1]], c = pos[t[2]], u = b - a, w = c - a;
        const V3 f{u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
        for (quint32 k : t) nrm[k] = nrm[k] + f;
    }
    const auto rgb = m_design.material.rgb;
    const float colour = packColour(quint8(rgb[0] * 255), quint8(rgb[1] * 255), quint8(rgb[2] * 255));
    s->mesh.reserve(pos.size() * 7);
    for (size_t i = 0; i < pos.size(); ++i) {
        const float l = std::max(std::sqrt(nrm[i][0] * nrm[i][0] + nrm[i][1] * nrm[i][1] + nrm[i][2] * nrm[i][2]), 1e-12f);
        s->mesh.insert(s->mesh.end(), {pos[i][0], pos[i][1], pos[i][2], nrm[i][0] / l, nrm[i][1] / l, nrm[i][2] / l, colour});
    }
    for (const auto &t : m.t) s->triangles.insert(s->triangles.end(), {t[0], t[1], t[2]});
    const Bounds b = Bounds::of(pos);
    s->low = {b.min[0], b.min[1], b.min[2]};
    s->high = {b.max[0], b.max[1], b.max[2]};
    s->showPoints = false;
    // A floor grid under it.
    const float span = std::max(b.max[0] - b.min[0], b.max[1] - b.min[1]) * 0.7f;
    const V3 mid = b.center();
    const float grid = packColour(40, 52, 72);
    for (int k = 0; k <= 10; ++k) {
        const float t = -span + 2 * span * k / 10;
        for (const V3 &p : {V3{mid[0] + t, mid[1] - span, b.min[2]}, V3{mid[0] + t, mid[1] + span, b.min[2]}, V3{mid[0] - span, mid[1] + t, b.min[2]}, V3{mid[0] + span, mid[1] + t, b.min[2]}})
            s->lines.insert(s->lines.end(), {p[0], p[1], p[2], 0, 0, 0, grid});
    }
    m_view->setScene(std::move(s));
}

void Designer::resetView()
{
    if (m_view) m_view->lookFrom(-40, 28);
}

QByteArray Designer::csv() const
{
    QByteArray out = "x_mm,r_mm,mach,p_over_pc,t_over_tc\n";
    const auto flow = m_design.flow();
    for (size_t i = 0; i < flow.size(); ++i)
        out += QStringLiteral("%1,%2,%3,%4,%5\n").arg(m_design.contour[i].first * 1000, 0, 'f', 3).arg(m_design.contour[i].second * 1000, 0, 'f', 3)
                   .arg(flow[i].mach, 0, 'f', 4).arg(flow[i].p, 0, 'f', 5).arg(flow[i].t, 0, 'f', 5).toLatin1();
    return out;
}

QString Designer::suggestedName(const QString &ext) const
{
    return QStringLiteral("nozzle-%1kN-eps%2.%3").arg(group(m_design.thrust / 1000, 0).remove(QLatin1Char(','))).arg(m_design.eps, 0, 'f', 0).arg(ext);
}

void Designer::save(const QString &kind, const QUrl &file)
{
    if (file.isEmpty()) return;
    const QString stem = suggestedName({}).chopped(1);
    const QByteArray bytes = kind == QLatin1String("stl") ? Solid::stl(clusterMesh(96, 400), stem)
                             : kind == QLatin1String("step") ? Solid::step(m_design, engines(), stem)
                                                             : csv();
    QFile f(file.isLocalFile() ? file.toLocalFile() : file.toString());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate) || f.write(bytes) != bytes.size()) {
        emit toast(tr("Couldn't save it: %1").arg(f.errorString()));
        return;
    }
    f.close();
    emit toast(tr("Saved %1").arg(QFileInfo(f.fileName()).fileName())); // on Android, the name behind the content URI
}

bool Designer::exportTo(const QString &folder)
{
    QDir().mkpath(folder);
    for (const QString &ext : {QStringLiteral("stl"), QStringLiteral("step"), QStringLiteral("csv")})
        save(ext, QUrl::fromLocalFile(QDir(folder).filePath(suggestedName(ext))));
    return true;
}
