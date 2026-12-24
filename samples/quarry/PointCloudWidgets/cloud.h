// A point cloud, a mesh, and the small tools both need: nearest neighbours (a k-d tree)
// and a loop over every core.
#pragma once

#include <QtGlobal>

#include <array>
#include <cmath>
#include <functional>
#include <utility>
#include <vector>

using V3 = std::array<float, 3>;

inline V3 operator+(V3 a, V3 b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
inline V3 operator-(V3 a, V3 b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 operator*(V3 a, float s) { return {a[0] * s, a[1] * s, a[2] * s}; }
inline float dot(V3 a, V3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V3 cross(V3 a, V3 b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline float length(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 normalized(V3 a) { const float l = length(a); return l > 0 ? a * (1 / l) : V3{0, 0, 1}; }

using Rgba = std::array<quint8, 4>;

struct Bounds
{
    V3 min{0, 0, 0}, max{0, 0, 0};
    static Bounds of(const std::vector<V3> &points);
    V3 center() const { return (min + max) * 0.5f; }
    V3 size() const { return max - min; }
    float radius() const { return length(max - min) / 2; }
};

struct Cloud
{
    std::vector<V3> pos;
    std::vector<Rgba> col; // empty, or one a point
    std::vector<V3> nrm;   // empty, or one a point (out of the surface once turned)
    size_t size() const { return pos.size(); }
    bool empty() const { return pos.empty(); }
    bool coloured() const { return !pos.empty() && col.size() == pos.size(); }
    bool hasNormals() const { return !pos.empty() && nrm.size() == pos.size(); }
    Bounds bounds() const { return Bounds::of(pos); }
    Cloud subset(const std::vector<size_t> &keep) const;
    // The typical distance from a point to its nearest neighbour (the median of a sample).
    float spacing() const;
};

struct Mesh
{
    std::vector<V3> pos, nrm;
    std::vector<Rgba> col;
    std::vector<quint32> idx; // triangles
    bool empty() const { return idx.empty(); }
};

// Height → colour: deep blue, teal, green, yellow, white.
Rgba heightColour(float t);

class KdTree
{
public:
    explicit KdTree(const std::vector<V3> &points);
    // The k nearest points to q: (squared distance, index), nearest first.
    std::vector<std::pair<float, quint32>> knn(V3 q, size_t k) const;

private:
    void build(size_t lo, size_t hi, int depth);
    void search(size_t lo, size_t hi, V3 q, size_t k, std::vector<std::pair<float, quint32>> &best) const;
    std::vector<std::pair<V3, quint32>> m_pts;
    std::vector<quint8> m_axis;
};

// f(i) for i in [0, n), on every core.
void parallelFor(size_t n, const std::function<void(size_t)> &f);
