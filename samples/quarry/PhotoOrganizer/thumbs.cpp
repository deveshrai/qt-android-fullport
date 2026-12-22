#include "thumbs.h"

#include "library.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QRunnable>
#include <QThreadPool>
#include <QTransform>
#include <QUrl>

namespace {

class ThumbResponse : public QQuickImageResponse, public QRunnable
{
public:
    explicit ThumbResponse(const QString &id) : m_id(id) { setAutoDelete(false); }
    QQuickTextureFactory *textureFactory() const override { return QQuickTextureFactory::textureFactoryForImage(m_image); }

    void run() override
    {
        // <turns>/<size>-<modified>/<percent-encoded path>
        const int turns = m_id.section(QLatin1Char('/'), 0, 0).toInt();
        const QString stamp = m_id.section(QLatin1Char('/'), 1, 1);
        const QString path = QUrl::fromPercentEncoding(m_id.section(QLatin1Char('/'), 2).toUtf8());
        const QString dir = Library::thumbsDir();
        const QString cached = dir + QLatin1Char('/')
                               + QString::fromLatin1(QCryptographicHash::hash((path + QLatin1Char('|') + stamp).toUtf8(),
                                                                              QCryptographicHash::Sha1).toHex())
                               + QStringLiteral("-%1.jpg").arg(turns);
        if (!m_image.load(cached)) {
            QImageReader reader(path);
            reader.setAutoTransform(true); // upright by its EXIF orientation
            QSize s = reader.size();
            if (s.isValid()) {
                // Decode small (a JPEG decodes at 1/2, 1/4, 1/8 for free): the shorter side
                // about Size. The orientation swaps the sides after scaling, which is fine.
                s.scale(ThumbProvider::Size, ThumbProvider::Size, Qt::KeepAspectRatioByExpanding);
                reader.setScaledSize(s);
            }
            QImage img = reader.read();
            if (!img.isNull()) {
                if (turns)
                    img = img.transformed(QTransform().rotate(90 * turns));
                QDir().mkpath(dir);
                img.save(cached, "JPEG", 85);
                m_image = img;
            }
        }
        emit finished();
    }

private:
    QString m_id;
    QImage m_image;
};

} // namespace

QQuickImageResponse *ThumbProvider::requestImageResponse(const QString &id, const QSize &)
{
    auto *r = new ThumbResponse(id);
    QThreadPool::globalInstance()->start(r);
    return r;
}
