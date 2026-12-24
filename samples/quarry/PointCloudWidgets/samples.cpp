#include "samples.h"

#include <QObject>

#include <cmath>

namespace Samples {

namespace {

const float Tau = 6.2831853f;

// A small, repeatable random source.
struct Rng
{
    quint64 s;
    float next()
    {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        return float(s >> 40) / float(1u << 24);
    }
    float gauss() { return (next() + next() + next() + next()) * 1.732f - 3.464f; }
};

V3 jitter(V3 p, Rng &r, float s) { return {p[0] + r.gauss() * s, p[1] + r.gauss() * s, p[2] + r.gauss() * s}; }

// A glazed vase with walls (outside, inside, rim and base): a closed shape.
Cloud vase(Rng &r)
{
    Cloud c;
    auto radius = [](float z) { return 0.32f + 0.16f * std::sin(z * 4.2f - 1.2f) + 0.05f * std::sin(z * 11.0f) * (1 - z); };
    const float h = 1.1f, wall = 0.035f;
    for (int n = 0; n < 70000; ++n) {
        const float z = r.next() * h, a = r.next() * Tau, which = r.next();
        V3 p;
        bool glaze;
        if (which < 0.62f) {
            const float rr = radius(z / h);
            p = {rr * std::cos(a), rr * std::sin(a), z};
            glaze = true;
        } else if (which < 0.9f) {
            const float rr = radius(z / h) - wall;
            p = {rr * std::cos(a), rr * std::sin(a), std::max(z, 0.06f)};
            glaze = false;
        } else if (which < 0.95f) { // the rim
            const float rr = radius(1) - wall * r.next();
            p = {rr * std::cos(a), rr * std::sin(a), h};
            glaze = true;
        } else { // the base, top and bottom
            const float rr = radius(0) * std::sqrt(r.next());
            p = {rr * std::cos(a), rr * std::sin(a), r.next() < 0.5f ? 0.0f : 0.06f};
            glaze = false;
        }
        c.pos.push_back(jitter(p, r, 0.002f));
        const bool band = std::sin(p[2] * 9) > 0.75f;
        c.col.push_back(glaze ? (band ? Rgba{235, 215, 160, 255} : Rgba{40, 90, 170, 255}) : Rgba{190, 140, 105, 255});
    }
    return c;
}

// Rolling ground with trees, as an airborne scanner sees it.
Cloud terrain(Rng &r)
{
    Cloud c;
    auto ground = [](float x, float y) {
        return 8 * std::sin(x * 0.021f) * std::cos(y * 0.017f) + 4 * std::sin(x * 0.053f + 1) * std::sin(y * 0.047f)
               + 1.5f * std::sin((x + y) * 0.13f);
    };
    struct Tree { float x, y, h; };
    std::vector<Tree> trees;
    for (int i = 0; i < 60; ++i) {
        const float x = r.next() * 200, y = r.next() * 200, h = 4 + r.next() * 6;
        trees.push_back({x, y, h});
    }
    for (int line = 0; line < 360; ++line) {
        const float y0 = line * 0.56f;
        for (int k = 0; k < 340; ++k) {
            const float x = k * 0.59f + r.next() * 0.3f, y = y0 + r.next() * 0.3f, g = ground(x, y);
            const Tree *tree = nullptr;
            for (const Tree &t : trees)
                if (std::hypot(x - t.x, y - t.y) < t.h * 0.35f) { tree = &t; break; }
            float z;
            Rgba col;
            if (tree && r.next() < 0.8f) {
                const float d = std::hypot(x - tree->x, y - tree->y) / (tree->h * 0.35f);
                z = ground(tree->x, tree->y) + tree->h * (1 - d * 0.8f) + r.gauss() * 0.3f;
                col = {46, quint8(110 + int(r.next() * 40)), 52, 255};
            } else {
                const float t = std::clamp((g + 14) / 28, 0.0f, 1.0f);
                z = g;
                col = {quint8(120 + 60 * t), quint8(130 + 30 * t), quint8(80 + 20 * t), 255};
            }
            c.pos.push_back({x, y, z + r.gauss() * 0.04f});
            c.col.push_back(col);
        }
    }
    return c;
}

// A (2, 3) torus knot: a tube around the curve.
Cloud knot(Rng &r)
{
    Cloud c;
    auto curve = [](float t) {
        const float rr = 1 + 0.45f * std::cos(3 * t);
        return V3{rr * std::cos(2 * t), rr * std::sin(2 * t), 0.45f * std::sin(3 * t)};
    };
    const float tube = 0.16f;
    for (int n = 0; n < 80000; ++n) {
        const float t = r.next() * Tau, a = r.next() * Tau;
        const V3 p0 = curve(t), d = normalized(curve(t + 1e-3f) - p0);
        const V3 up = std::abs(d[2]) < 0.9f ? V3{0, 0, 1} : V3{1, 0, 0};
        const V3 u = normalized(cross(d, up)), v = cross(d, u);
        const V3 p = p0 + (u * std::cos(a) + v * std::sin(a)) * tube;
        c.pos.push_back(jitter(p, r, 0.003f));
        const float h = t / Tau;
        auto rgb = [&](float o) { return quint8((std::sin((h + o) * Tau) * 0.5f + 0.5f) * 200 + 40); };
        c.col.push_back({rgb(0), rgb(0.33f), rgb(0.67f), 255});
    }
    return c;
}

// A smooth lumpy stone.
Cloud pebble(Rng &r)
{
    Cloud c;
    for (int n = 0; n < 50000; ++n) {
        const float z = r.next() * 2 - 1, a = r.next() * Tau, s = std::sqrt(1 - z * z);
        const V3 nn{s * std::cos(a), s * std::sin(a), z};
        const float bump = 1 + 0.12f * std::sin(3 * nn[0]) * std::cos(2 * nn[1]) + 0.08f * std::sin(5 * nn[2] + 1);
        c.pos.push_back(jitter({nn[0] * bump * 1.3f, nn[1] * bump, nn[2] * bump * 0.7f}, r, 0.006f));
        const quint8 g = quint8(150 + 40 * std::sin(nn[0] * 7) * std::cos(nn[2] * 5));
        c.col.push_back({g, quint8(g * 0.92f), quint8(g * 0.8f), 255});
    }
    return c;
}

} // namespace

QStringList names()
{
    return {QObject::tr("Scanned vase"), QObject::tr("Terrain (LiDAR)"), QObject::tr("Torus knot"), QObject::tr("Lumpy pebble")};
}

Cloud make(int which)
{
    Rng r{0x9e3779b97f4a7c15ull ^ quint64(which + 1)};
    Cloud c = which == 0 ? vase(r) : which == 1 ? terrain(r) : which == 2 ? knot(r) : pebble(r);
    // Stray points: 0.5% of them, anywhere in the box.
    const Bounds b = c.bounds();
    const size_t strays = c.size() / 200;
    for (size_t i = 0; i < strays; ++i) {
        V3 p;
        for (int k = 0; k < 3; ++k) p[k] = b.min[k] + (b.max[k] - b.min[k]) * (r.next() * 1.3f - 0.15f);
        c.pos.push_back(p);
        if (!c.col.empty()) c.col.push_back({200, 200, 200, 255});
    }
    return c;
}

} // namespace Samples
