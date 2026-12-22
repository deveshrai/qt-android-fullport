#include "process.h"

#include <QObject>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace Process {

namespace {

const float NaN = std::numeric_limits<float>::quiet_NaN();

quint64 edgeKey(quint32 a, quint32 b) { return (quint64(std::min(a, b)) << 32) | std::max(a, b); }

// The unit eigenvector of the smallest eigenvalue of a symmetric 3 × 3 matrix (Jacobi).
V3 leastAxis(double a[3][3])
{
    double v[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int it = 0; it < 24; ++it) {
        int p = 0, q = 1;
        double big = std::abs(a[0][1]);
        if (std::abs(a[0][2]) > big) { p = 0; q = 2; big = std::abs(a[0][2]); }
        if (std::abs(a[1][2]) > big) { p = 1; q = 2; big = std::abs(a[1][2]); }
        if (big < 1e-15) break;
        const double theta = (a[q][q] - a[p][p]) / (2 * a[p][q]);
        double t = (theta >= 0 ? 1 : -1) / (std::abs(theta) + std::sqrt(theta * theta + 1));
        if (theta == 0) t = 1;
        const double c = 1 / std::sqrt(t * t + 1), s = t * c;
        const double app = a[p][p], aqq = a[q][q], apq = a[p][q];
        a[p][p] = app - t * apq;
        a[q][q] = aqq + t * apq;
        a[p][q] = a[q][p] = 0;
        for (int r = 0; r < 3; ++r) {
            if (r != p && r != q) {
                const double arp = a[r][p], arq = a[r][q];
                a[r][p] = a[p][r] = c * arp - s * arq;
                a[r][q] = a[q][r] = s * arp + c * arq;
            }
            const double vrp = v[r][p], vrq = v[r][q];
            v[r][p] = c * vrp - s * vrq;
            v[r][q] = s * vrp + c * vrq;
        }
    }
    int k = 0;
    for (int i = 1; i < 3; ++i)
        if (a[i][i] < a[k][k]) k = i;
    return normalized({float(v[0][k]), float(v[1][k]), float(v[2][k])});
}

// Colours for a mesh's vertices: the nearest point's, or by height.
void colourMesh(Mesh &m, const Cloud &c)
{
    m.col.resize(m.pos.size());
    if (c.coloured()) {
        const KdTree tree(c.pos);
        parallelFor(m.pos.size(), [&](size_t i) { m.col[i] = c.col[tree.knn(m.pos[i], 1)[0].second]; });
    } else {
        const Bounds b = c.bounds();
        const float h = std::max(b.max[2] - b.min[2], 1e-9f);
        for (size_t i = 0; i < m.pos.size(); ++i)
            m.col[i] = heightColour((m.pos[i][2] - b.min[2]) / h);
    }
}

// Keeps the pieces with at least 2% of the triangles (drops specks of noise), and only
// the vertices still used.
void largestPieces(std::vector<V3> &pos, std::vector<quint32> &idx)
{
    std::vector<quint32> parent(pos.size());
    std::iota(parent.begin(), parent.end(), 0);
    auto find = [&](quint32 x) {
        while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
        return x;
    };
    for (size_t t = 0; t < idx.size(); t += 3) {
        const quint32 a = find(idx[t]);
        for (int k = 1; k < 3; ++k) {
            const quint32 b = find(idx[t + k]);
            if (a != b) parent[b] = a;
        }
    }
    std::vector<quint32> roots(idx.size() / 3);
    std::unordered_map<quint32, size_t> count;
    for (size_t t = 0; t < roots.size(); ++t)
        ++count[roots[t] = find(idx[t * 3])];
    const size_t total = roots.size();
    std::vector<quint32> remap(pos.size(), UINT32_MAX), out;
    std::vector<V3> kept;
    for (size_t t = 0; t < roots.size(); ++t) {
        if (count[roots[t]] * 50 < total) continue;
        for (int k = 0; k < 3; ++k) {
            const quint32 i = idx[t * 3 + k];
            if (remap[i] == UINT32_MAX) { remap[i] = quint32(kept.size()); kept.push_back(pos[i]); }
            out.push_back(remap[i]);
        }
    }
    pos = std::move(kept);
    idx = std::move(out);
}

// Closes holes of up to max edges: a fan of triangles round each loop's middle.
void fillHoles(std::vector<V3> &pos, std::vector<quint32> &idx, size_t max)
{
    std::unordered_set<quint64> directed;
    for (size_t t = 0; t < idx.size(); t += 3)
        for (int e = 0; e < 3; ++e)
            directed.insert((quint64(idx[t + e]) << 32) | idx[t + (e + 1) % 3]);
    std::unordered_map<quint32, std::vector<quint32>> next;
    for (size_t t = 0; t < idx.size(); t += 3)
        for (int e = 0; e < 3; ++e) {
            const quint32 a = idx[t + e], b = idx[t + (e + 1) % 3];
            if (!directed.count((quint64(b) << 32) | a))
                next[a].push_back(b);
        }
    std::vector<quint32> starts;
    for (const auto &kv : next) starts.push_back(kv.first);
    std::sort(starts.begin(), starts.end());
    auto fan = [&](const std::vector<quint32> &lp) {
        if (lp.size() < 3) return;
        V3 c{0, 0, 0};
        for (quint32 i : lp) c = c + pos[i];
        pos.push_back(c * (1.0f / lp.size()));
        const quint32 mid = quint32(pos.size() - 1);
        for (size_t k = 0; k < lp.size(); ++k)
            idx.insert(idx.end(), {lp[(k + 1) % lp.size()], lp[k], mid});
    };
    for (quint32 start : starts) {
        std::vector<quint32> lp{start};
        quint32 at = start;
        for (;;) {
            auto it = next.find(at);
            if (it == next.end() || it->second.empty()) break;
            const quint32 b = it->second.back();
            it->second.pop_back();
            if (lp.size() > max) break;
            auto found = std::find(lp.begin(), lp.end(), b);
            if (found != lp.end()) {
                // Back on the loop: that part is a simple loop.
                std::vector<quint32> part(found, lp.end());
                lp.erase(found, lp.end());
                fan(part);
                if (lp.empty()) break;
                lp.push_back(b);
            } else {
                lp.push_back(b);
            }
            at = b;
        }
    }
}

} // namespace

Cloud thin(const Cloud &c, float size)
{
    if (size <= 0 || c.empty())
        return c;
    struct Acc { V3 sum{0, 0, 0}; quint32 n = 0; size_t first = 0; };
    std::unordered_map<quint64, size_t> cell;
    std::vector<Acc> acc;
    for (size_t i = 0; i < c.size(); ++i) {
        const V3 &p = c.pos[i];
        const quint64 key = (quint64(quint32(qint32(std::floor(p[0] / size))) & 0x1fffff) << 42)
                            | (quint64(quint32(qint32(std::floor(p[1] / size))) & 0x1fffff) << 21)
                            | quint64(quint32(qint32(std::floor(p[2] / size))) & 0x1fffff);
        auto [it, fresh] = cell.try_emplace(key, acc.size());
        if (fresh) { acc.push_back({}); acc.back().first = i; }
        Acc &a = acc[it->second];
        a.sum = a.sum + p;
        ++a.n;
    }
    Cloud out;
    for (const Acc &a : acc) {
        out.pos.push_back(a.sum * (1.0f / a.n));
        if (c.coloured()) out.col.push_back(c.col[a.first]);
    }
    return out;
}

Cloud dropOutliers(const Cloud &c, size_t k, float sd, size_t *removed)
{
    if (removed) *removed = 0;
    if (c.size() <= k + 1)
        return c;
    const KdTree tree(c.pos);
    std::vector<float> mean(c.size());
    parallelFor(c.size(), [&](size_t i) {
        const auto n = tree.knn(c.pos[i], k + 1);
        float s = 0;
        for (size_t j = 1; j < n.size(); ++j) s += std::sqrt(n[j].first);
        mean[i] = s / k;
    });
    double m = 0, var = 0;
    for (float v : mean) m += v;
    m /= mean.size();
    for (float v : mean) var += (v - m) * (v - m);
    var /= mean.size();
    const double limit = m + sd * std::sqrt(var);
    std::vector<size_t> keep;
    for (size_t i = 0; i < c.size(); ++i)
        if (mean[i] <= limit) keep.push_back(i);
    if (removed) *removed = c.size() - keep.size();
    return c.subset(keep);
}

void normals(Cloud &c, size_t k, const Progress &p)
{
    const KdTree tree(c.pos);
    std::vector<std::vector<quint32>> neigh(c.size());
    parallelFor(c.size(), [&](size_t i) {
        for (const auto &n : tree.knn(c.pos[i], k)) neigh[i].push_back(n.second);
    });
    p(0.15, QObject::tr("Estimating normals"));
    std::vector<V3> nrm(c.size());
    parallelFor(c.size(), [&](size_t i) {
        double mean[3] = {0, 0, 0};
        for (quint32 j : neigh[i]) for (int r = 0; r < 3; ++r) mean[r] += c.pos[j][r];
        const double n = std::max<size_t>(1, neigh[i].size());
        for (double &m : mean) m /= n;
        double cov[3][3] = {};
        for (quint32 j : neigh[i]) {
            const double d[3] = {c.pos[j][0] - mean[0], c.pos[j][1] - mean[1], c.pos[j][2] - mean[2]};
            for (int r = 0; r < 3; ++r) for (int s = 0; s < 3; ++s) cov[r][s] += d[r] * d[s];
        }
        nrm[i] = leastAxis(cov);
    });
    p(0.3, QObject::tr("Turning the normals the same way"));
    // Prim's tree over the neighbour graph, cheapest where normals agree; each normal
    // turned to agree with the one it was reached from. Seeds highest first.
    std::vector<bool> seen(c.size());
    const V3 centre = c.bounds().center();
    std::vector<size_t> byHeight(c.size());
    std::iota(byHeight.begin(), byHeight.end(), 0);
    std::sort(byHeight.begin(), byHeight.end(), [&](size_t a, size_t b) { return c.pos[a][2] > c.pos[b][2]; });
    using Item = std::tuple<quint32, quint32, quint32>; // weight, point, reached from
    for (size_t seed : byHeight) {
        if (seen[seed]) continue;
        const V3 want = std::abs(dot(nrm[seed], {0, 0, 1})) > 0.3f ? V3{0, 0, 1} : c.pos[seed] - centre;
        if (dot(nrm[seed], want) < 0) nrm[seed] = nrm[seed] * -1;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;
        heap.push({0, quint32(seed), quint32(seed)});
        while (!heap.empty()) {
            const auto [w, i, from] = heap.top();
            heap.pop();
            if (seen[i]) continue;
            seen[i] = true;
            if (i != from && dot(nrm[i], nrm[from]) < 0) nrm[i] = nrm[i] * -1;
            for (quint32 j : neigh[i])
                if (!seen[j])
                    heap.push({quint32((1 - std::abs(dot(nrm[i], nrm[j]))) * 1e6f), j, i});
        }
    }
    c.nrm = std::move(nrm);
}

Mesh surface(const Cloud &c, int res, const Progress &p)
{
    const Bounds b = c.bounds();
    const V3 sz = b.size();
    const float cell = std::max({sz[0], sz[1], sz[2], 1e-9f}) / res;
    const V3 o = b.min - V3{3 * cell, 3 * cell, 3 * cell};
    qint64 dims[3];
    for (int k = 0; k < 3; ++k) dims[k] = qint64(std::ceil(sz[k] / cell)) + 7;
    const size_t total = size_t(dims[0] * dims[1] * dims[2]);
    auto key = [&](qint64 i, qint64 j, qint64 k) { return size_t((i * dims[1] + j) * dims[2] + k); };
    auto inside = [&](qint64 i, qint64 j, qint64 k) {
        return i >= 0 && j >= 0 && k >= 0 && i < dims[0] && j < dims[1] && k < dims[2];
    };
    auto at = [&](qint64 i, qint64 j, qint64 k) { return o + V3{i * cell, j * cell, k * cell}; };

    p(0.4, QObject::tr("Finding the grid near the points"));
    // Only the grid points near the data are kept (sorted, with their values alongside):
    // a whole grid at the finest detail would take hundreds of megabytes.
    std::vector<size_t> near;
    {
        std::vector<bool> mark(total);
        for (const V3 &q : c.pos) {
            const qint64 g[3] = {std::lround((q[0] - o[0]) / cell), std::lround((q[1] - o[1]) / cell), std::lround((q[2] - o[2]) / cell)};
            for (int di = -3; di <= 3; ++di)
                for (int dj = -3; dj <= 3; ++dj)
                    for (int dk = -3; dk <= 3; ++dk) {
                        const qint64 i = g[0] + di, j = g[1] + dj, k = g[2] + dk;
                        if (inside(i, j, k) && !mark[key(i, j, k)]) {
                            mark[key(i, j, k)] = true;
                            near.push_back(key(i, j, k));
                        }
                    }
        }
    }
    std::sort(near.begin(), near.end());
    auto slot = [&](qint64 i, qint64 j, qint64 k) -> qint64 {
        if (!inside(i, j, k)) return -1;
        const size_t kk = key(i, j, k);
        auto it = std::lower_bound(near.begin(), near.end(), kk);
        return it != near.end() && *it == kk ? qint64(it - near.begin()) : -1;
    };
    p(0.5, QObject::tr("Measuring the distance to the surface"));
    const KdTree tree(c.pos);
    auto unkey = [&](size_t key) {
        const qint64 k = qint64(key) % dims[2], j = (qint64(key) / dims[2]) % dims[1], i = qint64(key) / (dims[1] * dims[2]);
        return std::array<qint64, 3>{i, j, k};
    };
    const float limit = (3.5f * cell) * (3.5f * cell);
    std::vector<float> raw(near.size(), NaN);
    parallelFor(near.size(), [&](size_t n) {
        const auto [i, j, k] = unkey(near[n]);
        const V3 g = at(i, j, k);
        const auto ns = tree.knn(g, 8);
        if (ns.empty() || ns[0].first > limit) return;
        float s = 0, w = 0;
        for (const auto &[d2, id] : ns) {
            const float wt = std::exp(-d2 / (cell * cell)) + 1e-6f;
            s += wt * dot(g - c.pos[id], c.nrm[id]);
            w += wt;
        }
        raw[n] = s / w;
    });
    // One pass of averaging with the six neighbours: noise in the distances would make
    // little bubbles and doubled sheets.
    std::vector<float> sdf(near.size(), NaN);
    static const int six[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    parallelFor(near.size(), [&](size_t n) {
        if (std::isnan(raw[n])) return;
        const auto [i, j, k] = unkey(near[n]);
        float s = raw[n] * 2, cnt = 2;
        for (const auto &d : six) {
            const qint64 q = slot(i + d[0], j + d[1], k + d[2]);
            if (q >= 0 && !std::isnan(raw[q])) { s += raw[q]; cnt += 1; }
        }
        sdf[n] = s / cnt;
    });
    raw = {};
    auto val = [&](qint64 i, qint64 j, qint64 k) {
        const qint64 q = slot(i, j, k);
        return q >= 0 ? sdf[q] : NaN;
    };

    p(0.75, QObject::tr("Extracting the surface"));
    static const int corners[8][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {1, 1, 0}, {0, 0, 1}, {1, 0, 1}, {0, 1, 1}, {1, 1, 1}};
    static const int edges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    std::unordered_map<size_t, quint32> cellVertex;
    std::vector<V3> pos;
    for (size_t n = 0; n < near.size(); ++n) {
        const size_t kk = near[n];
        if (std::isnan(sdf[n])) continue;
        const auto [i, j, k] = unkey(kk);
        float v[8];
        bool ok = true, neg = false, nonneg = false;
        for (int q = 0; q < 8 && ok; ++q) {
            v[q] = val(i + corners[q][0], j + corners[q][1], k + corners[q][2]);
            ok = !std::isnan(v[q]);
            (v[q] < 0 ? neg : nonneg) = true;
        }
        if (!ok || !neg || !nonneg) continue;
        V3 s{0, 0, 0};
        int crossings = 0;
        for (const auto &e : edges) {
            if ((v[e[0]] < 0) != (v[e[1]] < 0)) {
                const float t = v[e[0]] / (v[e[0]] - v[e[1]]);
                for (int d = 0; d < 3; ++d) s[d] += corners[e[0]][d] + t * (corners[e[1]][d] - corners[e[0]][d]);
                ++crossings;
            }
        }
        pos.push_back(at(i, j, k) + s * (cell / crossings));
        cellVertex[kk] = quint32(pos.size() - 1);
    }
    std::vector<quint32> idx;
    auto cv = [&](qint64 i, qint64 j, qint64 k, quint32 &out) {
        if (!inside(i, j, k)) return false;
        auto it = cellVertex.find(key(i, j, k));
        if (it == cellVertex.end()) return false;
        out = it->second;
        return true;
    };
    for (size_t n = 0; n < near.size(); ++n) {
        const size_t kk = near[n];
        const float v0 = sdf[n];
        if (std::isnan(v0)) continue;
        const auto [i, j, k] = unkey(kk);
        for (int axis = 0; axis < 3; ++axis) {
            static const int A[3][3][3] = {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}}, {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}}};
            const int *a = A[axis][0], *bb = A[axis][1], *c2 = A[axis][2];
            const float v1 = val(i + a[0], j + a[1], k + a[2]);
            if (std::isnan(v1) || (v0 < 0) == (v1 < 0)) continue;
            quint32 q0, q1, q2, q3;
            if (!cv(i - bb[0] - c2[0], j - bb[1] - c2[1], k - bb[2] - c2[2], q0) || !cv(i - c2[0], j - c2[1], k - c2[2], q1)
                || !cv(i, j, k, q2) || !cv(i - bb[0], j - bb[1], k - bb[2], q3))
                continue;
            if (v0 < 0) idx.insert(idx.end(), {q0, q1, q2, q0, q2, q3});
            else idx.insert(idx.end(), {q0, q2, q1, q0, q3, q2});
        }
    }
    sdf = {};
    largestPieces(pos, idx);
    // Where two sheets touch along an edge (more than two triangles on it), take those
    // triangles out; then close the small holes left, and any the scan had.
    for (int pass = 0; pass < 6; ++pass) {
        std::unordered_map<quint64, quint32> count;
        for (size_t t = 0; t < idx.size(); t += 3)
            for (int e = 0; e < 3; ++e) ++count[edgeKey(idx[t + e], idx[t + (e + 1) % 3])];
        const size_t before = idx.size();
        std::vector<quint32> kept;
        for (size_t t = 0; t < idx.size(); t += 3) {
            bool bad = false;
            for (int e = 0; e < 3; ++e) bad = bad || count[edgeKey(idx[t + e], idx[t + (e + 1) % 3])] > 2;
            if (!bad) kept.insert(kept.end(), {idx[t], idx[t + 1], idx[t + 2]});
        }
        idx = std::move(kept);
        fillHoles(pos, idx, 200);
        if (idx.size() == before) break;
    }
    Mesh m;
    m.pos = std::move(pos);
    m.idx = std::move(idx);
    m.nrm = vertexNormals(m.pos, m.idx);
    colourMesh(m, c);
    return m;
}

Mesh terrain(const Cloud &c, int res)
{
    const Bounds b = c.bounds();
    const float size = std::max({b.max[0] - b.min[0], b.max[1] - b.min[1], 1e-9f});
    const float cell = size / res;
    const size_t nx = size_t(std::ceil((b.max[0] - b.min[0]) / cell)) + 1, ny = size_t(std::ceil((b.max[1] - b.min[1]) / cell)) + 1;
    std::vector<std::vector<float>> cells(nx * ny);
    for (const V3 &p : c.pos) {
        const size_t i = std::min(nx - 1, size_t((p[0] - b.min[0]) / cell)), j = std::min(ny - 1, size_t((p[1] - b.min[1]) / cell));
        cells[j * nx + i].push_back(p[2]);
    }
    // The median height in each cell (stray points don't pull it about), and only in
    // cells with a fair share of points (a lone stray isn't ground).
    std::vector<size_t> counts;
    for (const auto &v : cells) if (!v.empty()) counts.push_back(v.size());
    std::sort(counts.begin(), counts.end());
    const size_t enough = counts.empty() ? 1 : std::max<size_t>(2, counts[counts.size() / 2] / 4);
    std::vector<float> z(nx * ny, NaN);
    for (size_t i = 0; i < cells.size(); ++i) {
        auto &v = cells[i];
        if (v.size() < enough) continue;
        std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
        z[i] = v[v.size() / 2];
    }
    for (int pass = 0; pass < 3; ++pass) {
        const std::vector<float> prev = z;
        for (size_t j = 0; j < ny; ++j)
            for (size_t i = 0; i < nx; ++i) {
                if (!std::isnan(prev[j * nx + i])) continue;
                float s = 0;
                int n = 0;
                for (int dj = -1; dj <= 1; ++dj)
                    for (int di = -1; di <= 1; ++di) {
                        const qint64 a = qint64(i) + di, bb = qint64(j) + dj;
                        if ((di || dj) && a >= 0 && bb >= 0 && a < qint64(nx) && bb < qint64(ny) && !std::isnan(prev[bb * nx + a])) {
                            s += prev[bb * nx + a];
                            ++n;
                        }
                    }
                if (n >= 3) z[j * nx + i] = s / n;
            }
    }
    std::vector<V3> pos(nx * ny);
    for (size_t j = 0; j < ny; ++j)
        for (size_t i = 0; i < nx; ++i)
            pos[j * nx + i] = {b.min[0] + i * cell, b.min[1] + j * cell, z[j * nx + i]};
    std::vector<quint32> idx;
    for (size_t j = 0; j + 1 < ny; ++j)
        for (size_t i = 0; i + 1 < nx; ++i) {
            const quint32 a = quint32(j * nx + i), bb = a + 1, cc = a + quint32(nx), d = cc + 1;
            if (std::isnan(z[a]) || std::isnan(z[bb]) || std::isnan(z[cc]) || std::isnan(z[d])) continue;
            idx.insert(idx.end(), {a, bb, d, a, d, cc});
        }
    largestPieces(pos, idx);
    Mesh m;
    m.pos = std::move(pos);
    m.idx = std::move(idx);
    m.nrm = vertexNormals(m.pos, m.idx);
    colourMesh(m, c);
    return m;
}

void smooth(Mesh &m, int passes)
{
    std::vector<std::vector<quint32>> adj(m.pos.size());
    for (size_t t = 0; t < m.idx.size(); t += 3)
        for (int e = 0; e < 3; ++e) {
            const quint32 a = m.idx[t + e], b = m.idx[t + (e + 1) % 3];
            if (std::find(adj[a].begin(), adj[a].end(), b) == adj[a].end()) {
                adj[a].push_back(b);
                adj[b].push_back(a);
            }
        }
    for (int p = 0; p < passes; ++p)
        for (float f : {0.5f, -0.53f}) {
            const std::vector<V3> prev = m.pos;
            parallelFor(adj.size(), [&](size_t i) {
                if (adj[i].empty()) return;
                V3 mean{0, 0, 0};
                for (quint32 j : adj[i]) mean = mean + prev[j];
                m.pos[i] = prev[i] + (mean * (1.0f / adj[i].size()) - prev[i]) * f;
            });
        }
    m.nrm = vertexNormals(m.pos, m.idx);
}

std::vector<V3> vertexNormals(const std::vector<V3> &pos, const std::vector<quint32> &idx)
{
    std::vector<V3> n(pos.size(), V3{0, 0, 0});
    for (size_t t = 0; t < idx.size(); t += 3) {
        const V3 f = cross(pos[idx[t + 1]] - pos[idx[t]], pos[idx[t + 2]] - pos[idx[t]]); // area-weighted
        for (int k = 0; k < 3; ++k) n[idx[t + k]] = n[idx[t + k]] + f;
    }
    for (V3 &v : n) v = normalized(v);
    return n;
}

bool watertight(const Mesh &m)
{
    std::unordered_map<quint64, quint32> edges;
    for (size_t t = 0; t < m.idx.size(); t += 3)
        for (int e = 0; e < 3; ++e) ++edges[edgeKey(m.idx[t + e], m.idx[t + (e + 1) % 3])];
    if (edges.empty()) return false;
    for (const auto &kv : edges) if (kv.second != 2) return false;
    return true;
}

std::pair<double, double> areaVolume(const Mesh &m)
{
    double a = 0, v = 0;
    for (size_t t = 0; t < m.idx.size(); t += 3) {
        const V3 p0 = m.pos[m.idx[t]], p1 = m.pos[m.idx[t + 1]], p2 = m.pos[m.idx[t + 2]];
        a += length(cross(p1 - p0, p2 - p0)) / 2.0;
        v += dot(p0, cross(p1, p2)) / 6.0;
    }
    return {a, std::abs(v)};
}

} // namespace Process
