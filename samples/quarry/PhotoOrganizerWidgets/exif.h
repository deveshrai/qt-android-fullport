// EXIF: what a photo says about itself (when it was taken, the camera, the exposure, which
// way up, where), read from a JPEG's APP1 segment or a TIFF. And, for the sample photos, an
// APP1 segment written by hand. Only the tags the app shows.
#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include <optional>

namespace Exif {

struct Info
{
    QDateTime taken;   // DateTimeOriginal, or DateTime; invalid if neither
    QString camera;    // "Google Pixel 9" (the make left out when the model starts with it)
    QString lens;
    QString exposure;  // "1/250 s · f/4 · ISO 400 · 50 mm"
    int orientation = 1; // 1..8, as EXIF numbers them
    std::optional<std::pair<double, double>> gps; // latitude, longitude
};

// Reads the EXIF of a JPEG or TIFF file's first bytes (64 KB is plenty for EXIF).
Info read(const QByteArray &head);

// An APP1 segment (FF E1 ...) for a JPEG: camera make and model, when, exposure
// (1/denominator s, f-number × 10, ISO, focal length in mm), and a place if given.
QByteArray segment(const QString &make, const QString &model, const QDateTime &taken,
                   int exposureDenominator, int fTimesTen, int iso, int focal,
                   std::optional<std::pair<double, double>> gps);

} // namespace Exif
