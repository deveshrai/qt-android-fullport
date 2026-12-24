// Thumbnails, upright (their EXIF orientation, then the app's turns): made on Qt's thread pool
// and kept on disk, so a second look is a small JPEG read. And photos at full size.
#pragma once

#include <QCache>
#include <QImage>
#include <QObject>
#include <QPixmap>
#include <QSet>

#include <functional>

class QPainter;

class Thumbs : public QObject
{
    Q_OBJECT

public:
    static constexpr int Side = 320; // the shorter one
    static Thumbs *instance();
    QPixmap pixmap(const QString &key); // Library::thumb()'s; null: not made yet
    void clear() { m_pixmaps.clear(); }
    // The thumbnail filling the rectangle, what sticks out cut off; gray until it's made.
    static void paint(QPainter *painter, const QRectF &rect, const QString &key, qreal radius);
    // Reads the photo on another thread, at most `most` pixels wide or high, upright by its EXIF.
    static void readFull(const QString &path, int most, QObject *context, const std::function<void(const QImage &)> &done);

signals:
    void ready(); // another one was made

private:
    QCache<QString, QPixmap> m_pixmaps{128 * 1024}; // in KB
    QSet<QString> m_making;
};
