#include "cloud.h"

#include <algorithm>
#include <limits>
#include <thread>

Bounds Bounds::of(const std::vector<V3> &points)
{
    Bounds b;
    if (points.empty())
        return b;
    b.min = b.max = points.front();
    for (const V3 &p : points)
        for (int k = 0; k < 3; ++k) {
            b.min[k] = std::min(b.min[k], p[k]);
            b.max[k] = std::max(b.max[k], p[k]);
        }
    return b;
}

Cloud Cloud::subset(const std::vector<size_t> &keep) const
{
    Cloud c;
    c.pos.reserve(keep.size());
    for (size_t i : keep) c.pos.push_back(pos[i]);
    if (coloured())
        for (size_t i : keep) c.col.push_back(col[i]);
    if (hasNormals())
        for (size_t i : keep) c.nrm.push_back(nrm[i]);
    return c;
}

float Cloud::spacing() const
{
    if (size() < 2)
        return std::max(bounds().radius() * 0.01f, 1e-6f);
    const KdTree tree(pos);
    const size_t step = std::max<size_t>(1, size() / 2000);
    std::vector<float> d;
    for (size_t i = 0; i < size(); i += step) {
        const auto n = tree.knn(pos[i], 2);
        if (n.size() > 1 && n[1].first > 0)
            d.push_back(std::sqrt(n[1].first));
    }
    if (d.empty())
        return std::max(bounds().radius() * 0.01f, 1e-6f);
    std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end());
    return d[d.size() / 2];
}

Rgba heightColour(float t)
{
    static const float stops[5][3] = {{37, 52, 148}, {20, 160, 170}, {94, 201, 98}, {240, 215, 90}, {250, 250, 240}};
    t = std::clamp(t, 0.0f, 1.0f) * 4;
    const int i = std::min(int(std::floor(t)), 3);
    const float f = t - i;
    Rgba c{0, 0, 0, 255};
    for (int k = 0; k < 3; ++k)
        c[k] = quint8(stops[i][k] + (stops[i + 1][k] - stops[i][k]) * f);
    return c;
}

KdTree::KdTree(const std::vector<V3> &points)
{
    m_pts.reserve(points.size());
    for (size_t i = 0; i < points.size(); ++i)
        m_pts.push_back({points[i], quint32(i)});
    m_axis.assign(m_pts.size(), 0);
    build(0, m_pts.size(), 0);
}

void KdTree::build(size_t lo, size_t hi, int depth)
{
    if (hi - lo <= 1 || depth > 64)
        return;
    V3 a{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
    V3 b = a * -1;
    for (size_t i = lo; i < hi; ++i)
        for (int k = 0; k < 3; ++k) {
            a[k] = std::min(a[k], m_pts[i].first[k]);
            b[k] = std::max(b[k], m_pts[i].first[k]);
        }
    int ax = 0;
    for (int k = 1; k < 3; ++k)
        if (b[k] - a[k] > b[ax] - a[ax]) ax = k;
    const size_t m = (lo + hi) / 2;
    std::nth_element(m_pts.begin() + lo, m_pts.begin() + m, m_pts.begin() + hi,
                     [ax](const auto &p, const auto &q) { return p.first[ax] < q.first[ax]; });
    m_axis[m] = quint8(ax);
    build(lo, m, depth + 1);
    build(m + 1, hi, depth + 1);
}

std::vector<std::pair<float, quint32>> KdTree::knn(V3 q, size_t k) const
{
    std::vector<std::pair<float, quint32>> best;
    best.reserve(k + 1);
    if (k > 0)
        search(0, m_pts.size(), q, k, best);
    return best;
}

void KdTree::search(size_t lo, size_t hi, V3 q, size_t k, std::vector<std::pair<float, quint32>> &best) const
{
    if (lo >= hi)
        return;
    const size_t m = (lo + hi) / 2;
    const auto &[p, id] = m_pts[m];
    const V3 d3 = q - p;
    const float d = dot(d3, d3);
    if (best.size() < k || d < best.back().first) {
        auto at = std::upper_bound(best.begin(), best.end(), d, [](float v, const auto &b) { return v < b.first; });
        best.insert(at, {d, id});
        if (best.size() > k) best.pop_back();
    }
    const int ax = m_axis[m];
    const float diff = q[ax] - p[ax];
    if (diff < 0) {
        search(lo, m, q, k, best);
        if (best.size() < k || diff * diff < best.back().first) search(m + 1, hi, q, k, best);
    } else {
        search(m + 1, hi, q, k, best);
        if (best.size() < k || diff * diff < best.back().first) search(lo, m, q, k, best);
    }
}

void parallelFor(size_t n, const std::function<void(size_t)> &f)
{
    const size_t threads = std::clamp<size_t>(std::thread::hardware_concurrency(), 1, 16);
    if (n < 4096 || threads == 1) {
        for (size_t i = 0; i < n; ++i) f(i);
        return;
    }
    const size_t chunk = (n + threads - 1) / threads;
    std::vector<std::thread> pool;
    for (size_t t = 0; t < threads; ++t)
        pool.emplace_back([&, t] {
            for (size_t i = t * chunk; i < std::min(n, (t + 1) * chunk); ++i) f(i);
        });
    for (auto &th : pool) th.join();
}
