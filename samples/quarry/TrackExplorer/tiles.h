// Map and elevation tiles: OpenStreetMap's, and Terrarium elevation tiles (AWS open data),
// fetched once and kept on disk. image() answers at once with what's here (or a null image)
// and asks for the rest; ready() says when more has arrived.
#pragma once
#include <QCache>
#include <QImage>
#include <QObject>
#include <QSet>

class QNetworkAccessManager;

class Tiles : public QObject
{
    Q_OBJECT
public:
    enum Kind { Map, Elevation };
    static Tiles *instance();
    QImage image(Kind kind, int z, int x, int y);
    void setOffline(bool offline) { m_offline = offline; }
    bool offline() const { return m_offline; }
    static double height(const QImage &terrarium, double px, double py); // metres, bilinear

    static double lonToX(double lon, int z);
    static double latToY(double lat, int z);
    static double xToLon(double x, int z);
    static double yToLat(double y, int z);

signals:
    void ready();

private:
    explicit Tiles(QObject *parent = nullptr);
    QString path(Kind kind, int z, int x, int y) const;
    void fetch(Kind kind, int z, int x, int y, const QString &key, const QString &file);
    QNetworkAccessManager *m_net;
    QCache<QString, QImage> m_memory{400};
    QSet<QString> m_pending, m_failed;
    bool m_offline = false;
};
