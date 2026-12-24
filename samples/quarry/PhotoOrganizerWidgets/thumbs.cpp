#include "thumbs.h"

#include "library.h"

#include <QCryptographicHash>
#include <QDir>
#include <QImageReader>
#include <QPainter>
#include <QPointer>
#include <QThreadPool>
#include <QTransform>

// The key: <turns>/<size>-<modified>/<path>.
static QImage makeThumb(const QString &key)
{
    const int turns = key.section(QLatin1Char('/'), 0, 0).toInt();
    const QString stamp = key.section(QLatin1Char('/'), 1, 1), path = key.section(QLatin1Char('/'), 2), dir = Library::thumbsDir();
    const QByteArray name = QCryptographicHash::hash((path + QLatin1Char('|') + stamp).toUtf8(), QCryptographicHash::Sha1).toHex();
    const QString kept = dir + QLatin1Char('/') + QString::fromLatin1(name) + QStringLiteral("-%1.jpg").arg(turns);
    QImage image;
    if (image.load(kept))
        return image;
    QImageReader reader(path);
    reader.setAutoTransform(true); // upright by its EXIF orientation
    if (QSize size = reader.size(); size.isValid()) {
        // Decode it small: a JPEG decodes at 1/2, 1/4 or 1/8 for free.
        size.scale(Thumbs::Side, Thumbs::Side, Qt::KeepAspectRatioByExpanding);
        reader.setScaledSize(size);
    }
    image = reader.read();
    if (image.isNull())
        return image;
    if (turns)
        image = image.transformed(QTransform().rotate(90 * turns));
    QDir().mkpath(dir);
    image.save(kept, "JPEG", 85);
    return image;
}

Thumbs *Thumbs::instance()
{
    static Thumbs *thumbs = new Thumbs;
    return thumbs;
}

QPixmap Thumbs::pixmap(const QString &key)
{
    if (key.isEmpty())
        return {};
    if (const QPixmap *made = m_pixmaps.object(key))
        return *made;
    if (!m_making.contains(key)) {
        m_making.insert(key);
        QThreadPool::globalInstance()->start([this, key] {
            const QImage image = makeThumb(key);
            QMetaObject::invokeMethod(this, [this, key, image] {
                m_making.remove(key);
                m_pixmaps.insert(key, new QPixmap(QPixmap::fromImage(image)), int(image.sizeInBytes() / 1024) + 1);
                emit ready();
            });
        });
    }
    return {};
}

void Thumbs::paint(QPainter *painter, const QRectF &rect, const QString &key, qreal radius)
{
    const QPixmap picture = instance()->pixmap(key);
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    painter->setPen(Qt::NoPen);
    if (picture.isNull()) {
        painter->setBrush(QColor(0xf3, 0xf4, 0xf6));
    } else {
        const qreal scale = qMax(rect.width() / picture.width(), rect.height() / picture.height());
        QBrush brush(picture);
        brush.setTransform(QTransform::fromTranslate(rect.center().x() - picture.width() * scale / 2, rect.center().y() - picture.height() * scale / 2).scale(scale, scale));
        painter->setBrush(brush);
    }
    painter->drawRoundedRect(rect, radius, radius);
    painter->restore();
}

void Thumbs::readFull(const QString &path, int most, QObject *context, const std::function<void(const QImage &)> &done)
{
    QPointer<QObject> alive(context);
    QThreadPool::globalInstance()->start([path, most, alive, done] {
        QImageReader reader(path);
        reader.setAutoTransform(true);
        if (QSize size = reader.size(); size.isValid() && (size.width() > most || size.height() > most))
            reader.setScaledSize(size.scaled(most, most, Qt::KeepAspectRatio));
        const QImage image = reader.read();
        QMetaObject::invokeMethod(instance(), [alive, done, image] {
            if (alive)
                done(image);
        });
    });
}
