// Cleaning, normals, and meshes from points (a port of the original's process.rs).
// - Thinning: one point per cube of a set size (the average of those in it).
// - Outliers: points whose mean distance to their k nearest neighbours is more than so
//   many standard deviations above the cloud's.
// - Normals: the direction of least spread of each point's neighbours (PCA), turned to
//   agree with their neighbours' along a spanning tree (Hoppe et al. 1992).
// - Closed surfaces: a signed distance to the points' tangent planes on a grid near the
//   points, its zero surface by surface nets; specks dropped, pinches and small holes mended.
// - Terrain: the median height of the points over each cell of a grid, small holes filled.
// - Smoothing: Taubin's λ|μ (smooths without shrinking).
#pragma once

#include "cloud.h"

#include <QString>

#include <functional>

using Progress = std::function<void(double fraction, const QString &step)>;

namespace Process {

Cloud thin(const Cloud &c, float size);
Cloud dropOutliers(const Cloud &c, size_t k, float sd, size_t *removed = nullptr);
void normals(Cloud &c, size_t k, const Progress &p);
Mesh surface(const Cloud &c, int res, const Progress &p);
Mesh terrain(const Cloud &c, int res);
void smooth(Mesh &m, int passes);
std::vector<V3> vertexNormals(const std::vector<V3> &pos, const std::vector<quint32> &idx);
bool watertight(const Mesh &m);
std::pair<double, double> areaVolume(const Mesh &m); // the volume means something when watertight

} // namespace Process
