#include "sample.h"

#include "exif.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QImageWriter>

#include <array>
#include <cmath>

namespace Sample {
namespace {

QRgb hsv(float h, float s, float v)
{
    const float c = v * s;
    const float x = c * (1 - std::abs(std::fmod(h / 60.0f, 2.0f) - 1));
    float r = 0, g = 0, b = 0;
    switch (int(h / 60) % 6) {
    case 0: r = c; g = x; break;
    case 1: r = x; g = c; break;
    case 2: g = c; b = x; break;
    case 3: g = x; b = c; break;
    case 4: r = x; b = c; break;
    default: r = c; b = x; break;
    }
    const float m = v - c;
    return qRgb(int((r + m) * 255), int((g + m) * 255), int((b + m) * 255));
}

QImage picture(int w, int h, int seed)
{
    QImage img(w, h, QImage::Format_RGB32);
    const float hue = float(seed * 47 % 360);
    const float sunX = 0.25f + (seed % 5) * 0.12f, sunY = 0.3f + (seed % 3) * 0.08f;
    const QRgb sun = hsv(std::fmod(hue + 40, 360.0f), 0.25f, 1.0f);
    for (int y = 0; y < h; ++y) {
        auto *line = reinterpret_cast<QRgb *>(img.scanLine(y));
        const float fy = float(y) / h;
        const QRgb sky = hsv(hue, 0.45f + 0.3f * fy, 0.95f - 0.35f * fy);
        const QRgb near = hsv(std::fmod(hue + 150, 360.0f), 0.55f, 0.25f + 0.1f * (1 - fy));
        const QRgb far = hsv(std::fmod(hue + 120, 360.0f), 0.45f, 0.42f);
        for (int x = 0; x < w; ++x) {
            const float fx = float(x) / w;
            const float hill1 = 0.62f + 0.08f * std::sin(fx * 6 + seed);
            const float hill2 = 0.74f + 0.06f * std::cos(fx * 9 + seed * 2);
            const float d = std::sqrt((fx - sunX) * (fx - sunX) + std::pow((fy - sunY) * h / w, 2.0f));
            line[x] = fy > hill2 ? near : fy > hill1 ? far : d < 0.07f ? sun : sky;
        }
    }
    return img;
}

struct Camera { const char *make, *model; };
constexpr std::array<Camera, 4> kCameras{{{"Google", "Pixel 9"}, {"FUJIFILM", "X-T5"},
                                          {"Apple", "iPhone 16"}, {"SONY", "ILCE-7M4"}}};
constexpr std::array<std::pair<double, double>, 4> kPlaces{{{38.7223, -9.1393}, {51.5072, -0.1276},
                                                             {35.6764, 139.65}, {-33.8688, 151.2093}}};

} // namespace

QStringList write(const QString &dir, int count, const QDate &today)
{
    QStringList out;
    for (int i = 0; i < count; ++i) {
        const QDate date = today.addDays(-(i * 9 + i % 3));
        const QDateTime taken(date, QTime(8 + i % 11, (i * 7) % 60, (i * 13) % 60), QTimeZone::UTC);
        const QString folder = dir + QStringLiteral("/%1/%2").arg(date.year()).arg(date.month(), 2, 10, QLatin1Char('0'));
        QDir().mkpath(folder);
        const bool tall = i % 4 == 3;
        const QImage img = picture(tall ? 900 : 1200, tall ? 1200 : 800, i + 3);
        QByteArray jpeg;
        QBuffer buf(&jpeg);
        buf.open(QIODevice::WriteOnly);
        QImageWriter writer(&buf, "jpeg");
        writer.setQuality(86);
        if (!writer.write(img))
            continue;
        const Camera cam = kCameras[size_t(i) % kCameras.size()];
        std::optional<std::pair<double, double>> gps;
        if (i % 3 != 2)
            gps = kPlaces[size_t(i / 3) % kPlaces.size()];
        static const int shutter[] = {60, 125, 250, 500}, aperture[] = {18, 28, 40, 56},
                         iso[] = {100, 200, 400, 800}, focal[] = {24, 33, 50, 85};
        const QByteArray app1 = Exif::segment(QString::fromLatin1(cam.make), QString::fromLatin1(cam.model), taken,
                                              shutter[i % 4], aperture[i % 4], iso[i % 4], focal[i % 4], gps);
        const QByteArray bytes = jpeg.left(2) + app1 + jpeg.mid(2); // right after the start marker
        const QString path = folder + QStringLiteral("/PXL_%1.jpg").arg(i + 1, 3, 10, QLatin1Char('0'));
        QFile f(path);
        if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size())
            continue;
        f.setFileTime(taken, QFileDevice::FileModificationTime);
        f.close();
        out << path;
    }
    return out;
}

} // namespace Sample
