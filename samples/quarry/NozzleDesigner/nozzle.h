// The nozzle: ideal-rocket performance (isentropic flow of a calorically perfect gas,
// frozen at the chamber's composition) and the contour, a Rao 80% bell or a 15° cone, with
// the usual throat arcs (1.5 Rt upstream, 0.382 Rt downstream).
#pragma once

#include <array>
#include <optional>
#include <utility>
#include <vector>

namespace Nozzle {

constexpr double G0 = 9.80665;

struct Propellant { const char *name; double gamma, tc /* K */, molar /* g/mol */; };
struct Material { const char *name; double strength /* MPa */, density /* kg/m³ */; std::array<float, 3> rgb; };
extern const std::vector<Propellant> Propellants;
extern const std::vector<Material> Materials;

struct Inputs
{
    int propellant = 0;
    double pc = 70;            // chamber pressure, bar
    double contraction = 4;
    double lstar = 1.1;        // m
    std::optional<double> thrust = 50; // kN at the design altitude, when sized by thrust
    std::optional<double> throat;      // mm, when sized by the throat
    double altitude = 0;       // km
    std::optional<double> eps; // the expansion ratio; none: the best at the altitude
    bool bell = true;
    int material = 1;
    double safety = 2;
};

double ambient(double km); // US Standard Atmosphere 1976, Pa (to 84 km)
double areaRatio(double m, double g);
double mach(double ar, double g, bool supersonic);
double pressureRatio(double m, double g);
double temperatureRatio(double m, double g);
std::pair<double, double> raoAngles(double eps); // θn, θe, degrees

struct Flow { double x, mach, p, t; }; // p/pc, T/Tc

// The inner wall as curves, chamber to exit, each starting where the one before ends.
// (x, r) in metres. A line has two points; an arc its start, centre and end (always less
// than half a turn); a bell its start, control point and end: a quadratic Bézier.
struct Curve
{
    enum Kind { Line, Arc, Bell } kind;
    std::vector<std::pair<double, double>> pts;
};

struct Design
{
    Propellant p;
    Material material;
    double g, eps;
    bool epsCapped;
    double me, pe, pa, pc, te, cstar, cf, cfSl, cfVac, thrust, mdot, ve;
    double rt, re, rc, xThroat, length; // m
    std::vector<std::pair<double, double>> contour; // the inner wall, (x, r) in metres, chamber to exit
    std::vector<Curve> curves;                      // the same wall, exactly, for CAD
    double wall, stress, mass;

    double isp(double cf) const { return cf * cstar / G0; }
    double thrustAt(double cf) const;
    bool separatesAtSeaLevel() const { return pe < 0.4 * 101325.0; }
    std::vector<Flow> flow() const;
};

Design design(const Inputs &i);

} // namespace Nozzle
