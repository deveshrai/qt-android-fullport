#include "nozzle.h"

#include <algorithm>
#include <cmath>

namespace Nozzle {

namespace {
const double Pi = 3.14159265358979323846;
double rad(double deg) { return deg * Pi / 180; }
} // namespace

const std::vector<Propellant> Propellants = {
    {"LOX / RP-1", 1.22, 3670, 22.2},
    {"LOX / LH2", 1.20, 3400, 13.4},
    {"LOX / Methane", 1.21, 3550, 20.0},
    {"N2O / HTPB", 1.25, 3200, 26.0},
    {"H2O2 (90%)", 1.26, 1020, 22.1},
};

const std::vector<Material> Materials = {
    {"Copper alloy (GRCop-42)", 180, 8800, {0.85f, 0.52f, 0.36f}},
    {"Inconel 718", 900, 8190, {0.70f, 0.72f, 0.74f}},
    {"Stainless steel 316", 200, 8000, {0.78f, 0.80f, 0.82f}},
    {"Titanium Ti-6Al-4V", 600, 4430, {0.66f, 0.66f, 0.70f}},
    {"Niobium C-103", 250, 8850, {0.60f, 0.62f, 0.68f}},
    {"Aluminium 6061-T6", 150, 2700, {0.82f, 0.84f, 0.88f}},
};

double ambient(double km)
{
    const double h = std::max(km, 0.0);
    if (h <= 11) return 101325.0 * std::pow(1 - 0.0065 * h * 1000 / 288.15, 5.25588);
    if (h <= 20) return 22632.1 * std::exp(-(h - 11) * 1000 / 6341.62);
    return 5474.89 * std::exp(-(h - 20) * 1000 / 7000);
}

double areaRatio(double m, double g)
{
    const double k = (g + 1) / (2 * (g - 1));
    return (1 / m) * std::pow((2 / (g + 1)) * (1 + (g - 1) / 2 * m * m), k);
}

double mach(double ar, double g, bool supersonic)
{
    if (ar <= 1) return 1;
    double lo = supersonic ? 1 : 1e-6, hi = supersonic ? 60 : 1;
    for (int i = 0; i < 200; ++i) {
        const double mid = 0.5 * (lo + hi);
        if ((areaRatio(mid, g) < ar) == supersonic) lo = mid;
        else hi = mid;
    }
    return 0.5 * (lo + hi);
}

double pressureRatio(double m, double g) { return std::pow(1 + (g - 1) / 2 * m * m, -g / (g - 1)); }
double temperatureRatio(double m, double g) { return 1 / (1 + (g - 1) / 2 * m * m); }

namespace {

double machAtPressure(double pr, double g) { return std::sqrt(std::max(0.0, (std::pow(pr, -(g - 1) / g) - 1) * 2 / (g - 1))); }

double thrustCoefficient(double g, double pePc, double paPc, double eps)
{
    const double a = 2 * g * g / (g - 1) * std::pow(2 / (g + 1), (g + 1) / (g - 1)) * (1 - std::pow(pePc, (g - 1) / g));
    return std::sqrt(a) + (pePc - paPc) * eps;
}

std::vector<std::pair<double, double>> makeContour(double rt, double rc, double re, double eps, double lstar, bool bell)
{
    std::vector<std::pair<double, double>> pts;
    const double conv = rad(30);
    // The converging section: a fillet off the chamber wall (radius rc/2), a 30° cone, and
    // an arc of 1.5 Rt into the throat, worked out backwards from the throat at x = 0.
    const double r1 = 1.5 * rt;
    const double ax = -r1 * std::sin(conv), ar = rt + r1 * (1 - std::cos(conv));
    const double rf = 0.5 * rc;
    const double coneTop = rc - rf * (1 - std::cos(conv));
    const double coneLen = std::max(coneTop - ar, 0.0) / std::tan(conv);
    const double cylEnd = ax - coneLen - rf * std::sin(conv);
    // The chamber: its volume is L* times the throat's area.
    const double vConv = Pi / 3 * coneLen * (coneTop * coneTop + coneTop * ar + ar * ar);
    const double vCh = lstar * Pi * rt * rt;
    const double cylLen = std::max((vCh - vConv) / (Pi * rc * rc), rc * 0.5);
    const double x0 = cylEnd - cylLen;
    pts.push_back({x0, rc});
    pts.push_back({cylEnd, rc});
    for (int k = 1; k <= 8; ++k) {
        const double a = conv * k / 8;
        pts.push_back({cylEnd + rf * std::sin(a), rc - rf * (1 - std::cos(a))});
    }
    pts.push_back({ax, ar});
    for (int k = 1; k <= 12; ++k) {
        const double a = conv * (1 - k / 12.0);
        pts.push_back({-r1 * std::sin(a), rt + r1 * (1 - std::cos(a))});
    }
    // The diverging section: an arc of 0.382 Rt to θn, then the bell (a quadratic Bézier to
    // θe at the exit) or a 15° cone.
    const double r2 = 0.382 * rt;
    double tn = rad(15), te = rad(15);
    if (bell) {
        const auto [n, e] = raoAngles(eps);
        tn = rad(n);
        te = rad(e);
    }
    for (int k = 1; k <= 10; ++k) {
        const double a = tn * k / 10;
        pts.push_back({r2 * std::sin(a), rt + r2 * (1 - std::cos(a))});
    }
    const double nx = r2 * std::sin(tn), ny = rt + r2 * (1 - std::cos(tn));
    const double coneLength = (re - rt + r2 * (1 / std::cos(rad(15)) - 1)) / std::tan(rad(15));
    if (bell) {
        const double ex = 0.8 * coneLength;
        const double m1 = std::tan(tn), m2 = std::tan(te);
        const double qx = (re - ny + m1 * nx - m2 * ex) / (m1 - m2), qy = ny + m1 * (qx - nx);
        for (int k = 1; k <= 60; ++k) {
            const double t = k / 60.0, u = 1 - t;
            pts.push_back({u * u * nx + 2 * u * t * qx + t * t * ex, u * u * ny + 2 * u * t * qy + t * t * re});
        }
    } else {
        const double ex = nx + (re - ny) / std::tan(tn);
        for (int k = 1; k <= 20; ++k) {
            const double t = k / 20.0;
            pts.push_back({nx + t * (ex - nx), ny + t * (re - ny)});
        }
    }
    for (auto &p : pts) p.first -= x0; // from the chamber's start
    return pts;
}

} // namespace

std::pair<double, double> raoAngles(double eps)
{
    static const double T[7][3] = {{4, 21.5, 14}, {10, 26.5, 10}, {20, 29, 8.5}, {30, 30.5, 7.5}, {40, 31.5, 7}, {50, 32.5, 6.5}, {100, 35, 5.5}};
    const double e = std::log(std::clamp(eps, 4.0, 100.0));
    for (int w = 0; w + 1 < 7; ++w) {
        const double *a = T[w], *b = T[w + 1];
        if (e <= std::log(b[0])) {
            const double t = (e - std::log(a[0])) / (std::log(b[0]) - std::log(a[0]));
            return {a[1] + t * (b[1] - a[1]), a[2] + t * (b[2] - a[2])};
        }
    }
    return {35, 5.5};
}

Design design(const Inputs &i)
{
    Design d;
    d.p = Propellants[std::clamp<size_t>(size_t(std::max(0, i.propellant)), 0, Propellants.size() - 1)];
    d.material = Materials[std::clamp<size_t>(size_t(std::max(0, i.material)), 0, Materials.size() - 1)];
    const double g = d.g = d.p.gamma;
    const double r = 8314.462 / d.p.molar;
    const double pc = d.pc = i.pc * 1e5;
    const double pa = d.pa = ambient(i.altitude);
    const double gammaFn = std::sqrt(g) * std::pow(2 / (g + 1), (g + 1) / (2 * (g - 1)));
    d.cstar = std::sqrt(r * d.p.tc) / gammaFn;
    // Expansion: as chosen, or so that the exit pressure is the ambient one.
    d.epsCapped = false;
    if (i.eps) {
        d.eps = std::max(*i.eps, 1.1);
    } else {
        const double me = machAtPressure(std::max(pa / pc, 1e-9), g);
        const double e = areaRatio(std::max(me, 1.01), g);
        d.epsCapped = e > 300;
        d.eps = d.epsCapped ? 300 : e;
    }
    d.me = mach(d.eps, g, true);
    d.pe = pc * pressureRatio(d.me, g);
    d.cf = thrustCoefficient(g, d.pe / pc, pa / pc, d.eps);
    d.cfSl = thrustCoefficient(g, d.pe / pc, 101325.0 / pc, d.eps);
    d.cfVac = thrustCoefficient(g, d.pe / pc, 0, d.eps);
    const double at = i.thrust ? *i.thrust * 1000 / (std::max(d.cf, 0.05) * pc) : i.throat ? Pi * std::pow(*i.throat / 2000, 2) : 0.001;
    d.rt = std::sqrt(at / Pi);
    d.re = d.rt * std::sqrt(d.eps);
    d.rc = d.rt * std::sqrt(std::max(i.contraction, 1.2));
    d.contour = makeContour(d.rt, d.rc, d.re, d.eps, i.lstar, i.bell);
    d.xThroat = std::min_element(d.contour.begin(), d.contour.end(), [](auto &a, auto &b) { return a.second < b.second; })->first;
    d.length = d.contour.back().first;
    // Wall: thin-walled hoop stress at the chamber, with the safety factor; at least 1 mm.
    const double strength = d.material.strength * 1e6;
    d.wall = std::max(i.safety * pc * d.rc / strength, 0.001);
    d.stress = pc * d.rc / d.wall / 1e6;
    double area = 0;
    for (size_t k = 0; k + 1 < d.contour.size(); ++k) {
        const auto a = d.contour[k], b = d.contour[k + 1];
        area += Pi * (a.second + b.second) * std::hypot(b.first - a.first, b.second - a.second);
    }
    d.mass = area * d.wall * d.material.density;
    d.te = d.p.tc * temperatureRatio(d.me, g);
    d.thrust = d.cf * pc * at;
    d.mdot = pc * at / d.cstar;
    d.ve = std::sqrt(2 * g / (g - 1) * r * d.p.tc * (1 - std::pow(d.pe / pc, (g - 1) / g)));
    return d;
}

double Design::thrustAt(double c) const { return c * pc * Pi * rt * rt; }

std::vector<Flow> Design::flow() const
{
    std::vector<Flow> f;
    for (const auto &[x, r] : contour) {
        const double m = mach((r / rt) * (r / rt), g, x > xThroat);
        f.push_back({x, m, pressureRatio(m, g), temperatureRatio(m, g)});
    }
    return f;
}

} // namespace Nozzle
