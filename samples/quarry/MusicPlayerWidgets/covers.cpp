#include "covers.h"

#include "kit.h"
#include "tags.h"

#include <QCoreApplication>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QThreadPool>
#include <QUrl>

// `source`: inside:<audio file>, or a picture's address.
static QImage readCover(const QString &source, int side)
{
    static const QString inside = QStringLiteral("inside:");
    QImage image;
    if (source.startsWith(inside)) {
        Tags::Info info;
        if (Tags::read(source.mid(inside.size()), &info, true))
            image = QImage::fromData(info.cover);
    } else {
        const QUrl url(source);
        image = QImage(url.isLocalFile() ? url.toLocalFile() : source);
    }
    if (image.isNull())
        return image;
    // Filling the square, with what sticks out cut off.
    image = image.scaled(side, side, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    return image.copy((image.width() - side) / 2, (image.height() - side) / 2, side, side);
}

Covers *Covers::instance()
{
    static Covers *covers = new Covers;
    return covers;
}

QPixmap Covers::pixmap(const QString &source, int side)
{
    if (source.isEmpty() || side <= 0)
        return {};
    const QString key = source + QLatin1Char('@') + QString::number(side);
    if (const QPixmap *kept = m_pixmaps.object(key))
        return *kept;
    if (!m_reading.contains(key)) {
        m_reading.insert(key);
        QThreadPool::globalInstance()->start([this, source, side, key] {
            const QImage image = readCover(source, side);
            QMetaObject::invokeMethod(this, [this, key, image] {
                m_reading.remove(key);
                m_pixmaps.insert(key, new QPixmap(QPixmap::fromImage(image)), int(image.sizeInBytes() / 1024) + 1); // a null one too: it won't be read again
                emit ready();
            });
        });
    }
    return {};
}

void Covers::paint(QPainter *painter, const QRectF &rect, const QVariantMap &item)
{
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    const qreal radius = qMin(rect.width() * 0.08, kit::em() * 0.6), ratio = painter->device()->devicePixelRatioF();
    const QPixmap picture = instance()->pixmap(item.value(QStringLiteral("cover")).toString(), qRound(rect.width() * ratio));
    painter->setPen(Qt::NoPen);
    if (!picture.isNull()) {
        QBrush brush(picture);
        brush.setTransform(QTransform::fromTranslate(rect.left(), rect.top()).scale(rect.width() / picture.width(), rect.height() / picture.height()));
        painter->setBrush(brush);
        painter->drawRoundedRect(rect, radius, radius);
    } else {
        const QString named = item.value(QStringLiteral("tint")).toString();
        const QColor tint = named.isEmpty() ? kit::colors().button : QColor(named);
        QLinearGradient gradient(rect.topLeft(), rect.bottomLeft());
        gradient.setColorAt(0, tint.lighter(115));
        gradient.setColorAt(1, tint.darker(180));
        painter->setBrush(gradient);
        painter->drawRoundedRect(rect, radius, radius);
        QFont font = kit::font(1, QFont::Bold);
        font.setPixelSize(qMax(1, qRound(rect.height() * 0.32)));
        painter->setFont(font);
        painter->setPen(QColor(255, 255, 255, 230));
        const QString letters = item.value(QStringLiteral("letters")).toString();
        painter->drawText(rect, Qt::AlignCenter, letters.isEmpty() ? QStringLiteral("♪") : letters);
    }
    painter->restore();
}

// --- CoverView ---

CoverView::CoverView(QWidget *parent)
    : QWidget(parent)
{
    connect(Covers::instance(), &Covers::ready, this, qOverload<>(&QWidget::update));
}

void CoverView::setItem(const QVariantMap &item)
{
    m_item = item;
    update();
}

void CoverView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const int side = qMin(width(), height());
    Covers::paint(&p, QRectF((width() - side) / 2, (height() - side) / 2, side, side), m_item);
}
