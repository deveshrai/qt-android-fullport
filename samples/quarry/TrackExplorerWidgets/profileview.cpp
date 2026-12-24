#include "profileview.h"

#include "kit.h"
#include "library.h"

#include <QDateTime>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <cmath>

using kit::em;

ProfileView::ProfileView(QWidget *parent)
    : QWidget(parent)
{
    setFixedHeight(em(7));
    setCursor(Qt::CrossCursor);
}

void ProfileView::setLibrary(Library *library)
{
    m_library = library;
    auto take = [this] {
        m_rows = m_library->profile();
        update();
    };
    connect(library, &Library::currentChanged, this, take);
    connect(library, &Library::settingsChanged, this, take);
    take();
}

void ProfileView::setMarker(int point)
{
    m_marker = point;
    update();
}

void ProfileView::follow(QMouseEvent *event) { emit moved(m_library->nearest(qBound(0.0, event->position().x() / qMax(1, width()), 1.0))); }

static double at(const QVariant &row, const char *key) { return row.toMap().value(QLatin1String(key)).toDouble(); }

void ProfileView::paintEvent(QPaintEvent *)
{
    if (m_rows.isEmpty())
        return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal top = em(1.5), h = height() - top, total = qMax(1.0, at(m_rows.last(), "d"));
    double lo = 1e18, hi = -1e18;
    for (const QVariant &r : std::as_const(m_rows))
        if (const double e = at(r, "ele"); !std::isnan(e)) {
            lo = qMin(lo, e);
            hi = qMax(hi, e);
        }
    QPolygonF line;
    if (hi >= lo) {
        const double span = qMax(10.0, hi - lo);
        for (const QVariant &r : std::as_const(m_rows))
            if (const double e = at(r, "ele"); !std::isnan(e))
                line << QPointF(at(r, "d") / total * width(), top + h - 2 - (e - lo) / span * (h - 6));
    }
    const QColor orange(0xea, 0x58, 0x0c);
    if (line.size() > 1) {
        QPainterPath area;
        area.addPolygon(line);
        area.lineTo(width(), height());
        area.lineTo(0, height());
        area.closeSubpath();
        QLinearGradient fill(0, top, 0, height());
        fill.setColorAt(0, QColor(234, 88, 12, 115));
        fill.setColorAt(1, QColor(234, 88, 12, 13));
        p.fillPath(area, fill);
        p.setPen(QPen(orange, 2));
        p.drawPolyline(line);
        p.setPen(kit::colors().muted);
        p.setFont(kit::font(0.8));
        p.drawText(QPointF(4, top + em(0.8)), QStringLiteral("%1 m").arg(qRound(hi)));
        p.drawText(QPointF(4, height() - 4), QStringLiteral("%1 m").arg(qRound(lo)));
    }
    p.setFont(kit::font(1));
    p.setPen(kit::colors().ink);
    const QRectF words(0, 0, width(), em(1.4));
    if (m_marker < 0) {
        p.setPen(kit::colors().muted);
        p.drawText(words, Qt::AlignLeft | Qt::AlignVCenter, tr("Drag along the profile to follow the track."));
        return;
    }
    QVariant here = m_rows.first();
    for (const QVariant &r : std::as_const(m_rows))
        if (qAbs(at(r, "i") - m_marker) < qAbs(at(here, "i") - m_marker))
            here = r;
    p.fillRect(QRectF(at(here, "d") / total * width() - 1, top, 2, h), kit::colors().ink);
    QStringList said{m_library->formatDistance(at(here, "d"))};
    if (!std::isnan(at(here, "ele")))
        said << QStringLiteral("%1 m").arg(qRound(at(here, "ele")));
    if (at(here, "time") > 0)
        said << QDateTime::fromSecsSinceEpoch(qint64(at(here, "time"))).toUTC().toString(QStringLiteral("HH:mm:ss"));
    if (at(here, "hr") >= 0)
        said << QStringLiteral("%1 bpm").arg(at(here, "hr"));
    p.drawText(words, Qt::AlignLeft | Qt::AlignVCenter, said.join(QStringLiteral("  ·  ")));
}
