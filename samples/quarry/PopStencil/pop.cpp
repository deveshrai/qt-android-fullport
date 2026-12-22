#include "pop.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace Pop {

const Palette Palettes[6] = {
    {"Marilyn", 0xf7c600, {0x141414, 0xd6246e, 0xf28ab2, 0x3cc8e8, 0xfff3dc}},
    {"Electric", 0x1e3cff, {0x0b0b1a, 0xff2d87, 0xff9e2c, 0xfff23a, 0xf2fff8}},
    {"Mint", 0xff6b6b, {0x10201c, 0x1d7a6a, 0x3fd1a8, 0xb7f5de, 0xffffff}},
    {"Comic", 0xffe14d, {0x101010, 0xe3262e, 0x2b6cd9, 0x9fd3ff, 0xffffff}},
    {"Sunset", 0x5b2a86, {0x1a0f24, 0xc2185b, 0xff7043, 0xffca28, 0xfff8e1}},
    {"Noir", 0xe8e2d4, {0x0d0d0d, 0x4a4a4a, 0x8c8c8c, 0xc8c8c8, 0xffffff}},
};

QList<QColor> toneColors(const Palette &p, int tones)
{
    const int n = std::clamp(tones, 2, 5);
    QList<QColor> r;
    for (int i = 0; i < n; ++i) // spread over the five: 2 tones → darkest and lightest
        r << QColor(p.tones[std::min(4, (i * 4 + (n - 1) / 2) / (n - 1))]);
    return r;
}

QRect subjectBox(const QImage &mask, int cut, double margin)
{
    const int w = mask.width(), h = mask.height();
    int x0 = w, y0 = h, x1 = 0, y1 = 0;
    for (int y = 0; y < h; ++y) {
        const uchar *line = mask.constScanLine(y);
        for (int x = 0; x < w; ++x)
            if (line[x] > cut) {
                x0 = std::min(x0, x); y0 = std::min(y0, y);
                x1 = std::max(x1, x); y1 = std::max(y1, y);
            }
    }
    if (x1 <= x0 || y1 <= y0)
        return QRect(0, 0, w, h);
    const int m = int(std::max(x1 - x0, y1 - y0) * margin);
    x0 = std::max(0, x0 - m); y0 = std::max(0, y0 - m);
    x1 = std::min(w - 1, x1 + m); y1 = std::min(h - 1, y1 + m);
    return QRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
}

namespace {

// A box blur, twice (close to a Gaussian), with running sums.
std::vector<float> blur(std::vector<float> l, int w, int h, int radius)
{
    if (radius <= 0)
        return l;
    std::vector<float> t(l.size());
    for (int pass = 0; pass < 2; ++pass) {
        for (int y = 0; y < h; ++y) {
            const float *row = &l[size_t(y) * w];
            std::vector<double> sum(size_t(w) + 1, 0.0);
            for (int x = 0; x < w; ++x) sum[x + 1] = sum[x] + row[x];
            for (int x = 0; x < w; ++x) {
                const int a = std::max(0, x - radius), b = std::min(w - 1, x + radius);
                t[size_t(y) * w + x] = float((sum[b + 1] - sum[a]) / (b - a + 1));
            }
        }
        std::vector<double> sum(size_t(h) + 1);
        for (int x = 0; x < w; ++x) {
            sum[0] = 0;
            for (int y = 0; y < h; ++y) sum[y + 1] = sum[y] + t[size_t(y) * w + x];
            for (int y = 0; y < h; ++y) {
                const int a = std::max(0, y - radius), b = std::min(h - 1, y + radius);
                l[size_t(y) * w + x] = float((sum[b + 1] - sum[a]) / (b - a + 1));
            }
        }
    }
    return l;
}

// Brightness against the surroundings, so a white building stands out from a bright sky.
std::vector<float> toneLuma(const QImage &img, int radius)
{
    const int w = img.width(), h = img.height();
    std::vector<float> l(size_t(w) * h);
    for (int y = 0; y < h; ++y) {
        const uchar *line = img.constScanLine(y);
        for (int x = 0; x < w; ++x)
            l[size_t(y) * w + x] = 0.299f * line[x * 3] + 0.587f * line[x * 3 + 1] + 0.114f * line[x * 3 + 2];
    }
    const std::vector<float> wide = blur(l, w, h, std::max(2, std::max(w, h) / 24));
    for (size_t i = 0; i < l.size(); ++i)
        l[i] += 0.9f * (l[i] - wide[i]);
    return blur(std::move(l), w, h, radius);
}

// Each pixel takes the tone most of its 3 × 3 neighbourhood has: fewer specks.
void majority(Levels &lv, int passes)
{
    const int w = lv.width, h = lv.height;
    for (int p = 0; p < passes; ++p) {
        const std::vector<uchar> src = lv.data;
        for (int y = 1; y < h - 1; ++y)
            for (int x = 1; x < w - 1; ++x) {
                std::array<uchar, 8> count{};
                for (int dy = -1; dy <= 1; ++dy)
                    for (int dx = -1; dx <= 1; ++dx)
                        ++count[src[size_t(y + dy) * w + x + dx]];
                const auto best = std::max_element(count.begin(), count.end());
                if (*best >= 5)
                    lv.data[size_t(y) * w + x] = uchar(best - count.begin());
            }
    }
}

} // namespace

Levels posterize(const QImage &picture, const QImage &mask, const Settings &s)
{
    const int cut = int(std::clamp(s.sensitivity, 0.02, 0.98) * 255);
    const QRect box = s.wholePicture ? picture.rect() : subjectBox(mask, cut, 0.06);
    const double scale = double(s.size) / std::max(box.width(), box.height());
    const int w = std::max(1, int(std::lround(box.width() * scale))), h = std::max(1, int(std::lround(box.height() * scale)));
    const QImage crop = picture.copy(box).convertToFormat(QImage::Format_RGB888).scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const QImage m = mask.copy(box).scaled(w, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const std::vector<float> luma = toneLuma(crop, s.smoothing);
    std::vector<bool> inside(luma.size());
    std::vector<float> vals;
    for (int y = 0; y < h; ++y) {
        const uchar *line = m.constScanLine(y);
        for (int x = 0; x < w; ++x) {
            const size_t i = size_t(y) * w + x;
            inside[i] = s.wholePicture || line[x] > cut;
            if (inside[i])
                vals.push_back(luma[i]);
        }
    }
    std::sort(vals.begin(), vals.end());
    const int n = std::clamp(s.tones, 2, 5);
    std::vector<float> cuts;
    for (int k = 1; k < n; ++k)
        cuts.push_back(vals.empty() ? 128.f : vals[std::min(vals.size() - 1, vals.size() * k / n)]);
    Levels lv{w, h, n, std::vector<uchar>(luma.size())};
    for (size_t i = 0; i < luma.size(); ++i)
        lv.data[i] = inside[i] ? uchar(1 + std::count_if(cuts.begin(), cuts.end(), [&](float c) { return luma[i] > c; })) : 0;
    majority(lv, 2);
    return lv;
}

double autoSensitivity(const QImage &mask)
{
    std::array<quint64, 256> hist{};
    for (int y = 0; y < mask.height(); ++y) {
        const uchar *line = mask.constScanLine(y);
        for (int x = 0; x < mask.width(); ++x)
            ++hist[line[x]];
    }
    quint64 total = 0;
    double sum = 0;
    for (int i = 0; i < 256; ++i) { total += hist[i]; sum += double(i) * hist[i]; }
    // Where the split is best; when several thresholds are equally good (a gap between
    // two groups), their middle, so neither group is cut into.
    double sumB = 0, best = -1;
    quint64 wB = 0;
    int lo = 128, hi = 128;
    for (int t = 0; t < 256; ++t) {
        wB += hist[t];
        if (wB == 0) continue;
        const quint64 wF = total - wB;
        if (wF == 0) break;
        sumB += double(t) * hist[t];
        const double mB = sumB / wB, mF = (sum - sumB) / wF;
        const double between = double(wB) * double(wF) * (mB - mF) * (mB - mF);
        if (between > best * (1 + 1e-9)) { best = between; lo = hi = t; }
        else if (between >= best * (1 - 1e-9)) hi = t;
    }
    return std::clamp((lo + hi) / 2.0 / 255.0, 0.05, 0.9);
}

} // namespace Pop
