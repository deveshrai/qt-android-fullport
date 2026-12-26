// The nozzle as a solid: its contour turned about the axis, with the wall's thickness,
// closed at both ends; clusters of them; written out as STL (binary, triangles) and STEP
// (AP214, the true surfaces, a solid for each engine), in millimetres.
#pragma once

#include "nozzle.h"

#include <QByteArray>
#include <QString>

#include <array>
#include <utility>
#include <vector>

namespace Solid {

struct Mesh
{
    std::vector<std::array<double, 3>> v;
    std::vector<std::array<quint32, 3>> t;
    void append(const Mesh &o, std::array<double, 3> d);
};

Mesh revolve(const std::vector<std::pair<double, double>> &contour, double wall, int segments);
std::vector<std::pair<double, double>> cluster(int count, double pitch); // (y, z) of each engine, mm
QByteArray stl(const Mesh &m, const QString &name);
QByteArray step(const Nozzle::Design &d, const std::vector<std::pair<double, double>> &engines, const QString &name); // engines: (y, z), mm

} // namespace Solid
