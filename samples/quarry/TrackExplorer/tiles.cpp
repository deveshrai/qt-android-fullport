#include "tiles.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QStandardPaths>

#include <cmath>

Tiles *Tiles::instance()
{
    static Tiles *tiles = new Tiles;
    return tiles;
}

Tiles::Tiles(QObject *parent)
    : QObject(parent), m_net(new QNetworkAccessManager(this))
{
}

QString Tiles::path(Kind kind, int z, int x, int y) const
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + (kind == Map ? QStringLiteral("/osm/") : QStringLiteral("/terrarium/"))
        + QStringLiteral("%1/%2/%3.png").arg(z).arg(x).arg(y);
}

QImage Tiles::image(Kind kind, int z, int x, int y)
{
    const int n = 1 << z;
    if (y < 0 || y >= n)
        return {};
    x = ((x % n) + n) % n;
    const QString key = QStringLiteral("%1/%2/%3/%4").arg(int(kind)).arg(z).arg(x).arg(y);
    if (QImage *cached = m_memory.object(key))
        return *cached;
    const QString file = path(kind, z, x, y);
    QImage disk(file);
    if (!disk.isNull()) {
        m_memory.insert(key, new QImage(disk));
        return disk;
    }
    if (m_offline || m_pending.contains(key) || m_failed.contains(key))
        return {};
    m_pending.insert(key);
    // Items paint on Qt Quick's render thread; the network belongs to this object's own.
    QMetaObject::invokeMethod(this, [=, this] { fetch(kind, z, x, y, key, file); });
    return {};
}

void Tiles::fetch(Kind kind, int z, int x, int y, const QString &key, const QString &file)
{
    const QString url = kind == Map ? QStringLiteral("https://tile.openstreetmap.org/%1/%2/%3.png").arg(z).arg(x).arg(y)
                                    : QStringLiteral("https://s3.amazonaws.com/elevation-tiles-prod/terrarium/%1/%2/%3.png").arg(z).arg(x).arg(y);
    QNetworkRequest request{QUrl(url)};
    // OpenStreetMap asks every app to say what it is.
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("QtTrackExplorerSample/1.0"));
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, key, file] {
        reply->deleteLater();
        m_pending.remove(key);
        const QByteArray bytes = reply->readAll();
        QImage image;
        if (reply->error() != QNetworkReply::NoError || !image.loadFromData(bytes)) {
            m_failed.insert(key);
            return;
        }
        QDir().mkpath(QFileInfo(file).path());
        QFile out(file);
        if (out.open(QIODevice::WriteOnly))
            out.write(bytes);
        m_memory.insert(key, new QImage(image));
        emit ready();
    });
}

// Terrarium: height = R·256 + G + B/256 − 32768.
double Tiles::height(const QImage &t, double px, double py)
{
    auto at = [&t](int x, int y) {
        const QRgb c = t.pixel(std::clamp(x, 0, t.width() - 1), std::clamp(y, 0, t.height() - 1));
        return qRed(c) * 256.0 + qGreen(c) + qBlue(c) / 256.0 - 32768.0;
    };
    const int x0 = int(std::floor(px)), y0 = int(std::floor(py));
    const double fx = px - x0, fy = py - y0;
    return (at(x0, y0) * (1 - fx) + at(x0 + 1, y0) * fx) * (1 - fy) + (at(x0, y0 + 1) * (1 - fx) + at(x0 + 1, y0 + 1) * fx) * fy;
}

// Web Mercator, in tiles at zoom z.
double Tiles::lonToX(double lon, int z) { return (lon + 180) / 360 * (1 << z); }
double Tiles::latToY(double lat, int z)
{
    const double r = lat * M_PI / 180;
    return (1 - std::log(std::tan(r) + 1 / std::cos(r)) / M_PI) / 2 * (1 << z);
}
double Tiles::xToLon(double x, int z) { return x / (1 << z) * 360 - 180; }
double Tiles::yToLat(double y, int z) { return std::atan(std::sinh(M_PI * (1 - 2 * y / (1 << z)))) * 180 / M_PI; }
