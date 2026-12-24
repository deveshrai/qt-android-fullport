#include "photoview.h"

#include "kit.h"
#include "thumbs.h"

#include <QMouseEvent>
#include <QPainter>

PhotoView::PhotoView(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    connect(Thumbs::instance(), &Thumbs::ready, this, qOverload<>(&QWidget::update));
}

void PhotoView::setPhoto(const QString &path, const QString &thumb, int turns)
{
    m_thumb = thumb;
    m_turns = turns;
    if (path != m_path) {
        m_path = path;
        m_full = {};
        if (!path.isEmpty())
            Thumbs::readFull(path, 2560, this, [this, path](const QImage &image) {
                if (path == m_path) { // still the one that's shown
                    m_full = QPixmap::fromImage(image);
                    update();
                }
            });
    }
    update();
}

void PhotoView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    const bool full = !m_full.isNull();
    const QPixmap picture = full ? m_full : Thumbs::instance()->pixmap(m_thumb); // the thumbnail is turned already
    if (picture.isNull())
        return;
    const int turns = full ? m_turns : 0;
    const QSizeF room = turns % 2 ? QSizeF(height(), width()) : QSizeF(size()), shown = QSizeF(picture.size()).scaled(room, Qt::KeepAspectRatio);
    p.translate(width() / 2.0, height() / 2.0);
    p.rotate(90 * turns);
    p.drawPixmap(QRectF(-shown.width() / 2, -shown.height() / 2, shown.width(), shown.height()), picture, picture.rect());
}

void PhotoView::mousePressEvent(QMouseEvent *event) { m_pressed = event->position(); }

void PhotoView::mouseReleaseEvent(QMouseEvent *event)
{
    const double moved = event->position().x() - m_pressed.x();
    if (qAbs(moved) > kit::em(3))
        emit stepped(moved < 0 ? 1 : -1);
    else if (qAbs(moved) < kit::em(0.6) && m_pressed.x() < width() / 4.0)
        emit stepped(-1);
    else if (qAbs(moved) < kit::em(0.6) && m_pressed.x() > width() * 0.75)
        emit stepped(1);
}
