// The few geometry types the 3D view needs.
#pragma once

#include <QtGlobal>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

using V3 = std::array<float, 3>;
inline V3 operator+(V3 a, V3 b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
inline V3 operator-(V3 a, V3 b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 operator*(V3 a, float s) { return {a[0] * s, a[1] * s, a[2] * s}; }

struct Bounds
{
    V3 min{0, 0, 0}, max{0, 0, 0};
    static Bounds of(const std::vector<V3> &points)
    {
        Bounds b;
        if (points.empty()) return b;
        b.min = b.max = points.front();
        for (const V3 &p : points)
            for (int k = 0; k < 3; ++k) { b.min[k] = std::min(b.min[k], p[k]); b.max[k] = std::max(b.max[k], p[k]); }
        return b;
    }
    V3 center() const { return (min + max) * 0.5f; }
    V3 size() const { return max - min; }
    float radius() const { const V3 s = max - min; return std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]) / 2; }
};
