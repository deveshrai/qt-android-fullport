// The sample photos: landscapes the app paints itself, with EXIF written by hand (cameras,
// exposures, some with places), in year/month folders. A port of sample.rs.
#pragma once

#include <QDate>
#include <QStringList>

namespace Sample {
QStringList write(const QString &dir, int count, const QDate &today);
}
