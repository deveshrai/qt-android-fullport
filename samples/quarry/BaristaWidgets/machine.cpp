#include "machine.h"
#include "kit.h"

#include <QPainter>
#include <QFontDatabase>
#include <QPushButton>

using kit::em;

Machine::Machine(QWidget *parent)
    : QWidget(parent), m_refill(new QPushButton(tr("Refill"), this))
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    connect(m_refill, &QPushButton::clicked, this, &Machine::refill);
}

void Machine::setState(const State &state)
{
    m_state = state;
    m_refill->setEnabled(!state.busy);
    update();
}

QSize Machine::sizeHint() const { return {em(28), em(34)}; }
QSize Machine::minimumSizeHint() const { return {em(14), em(22)}; }
bool Machine::roomy() const { return width() >= em(19); }

void Machine::resizeEvent(QResizeEvent *)
{
    const int h = m_refill->sizeHint().height();
    if (roomy())
        m_refill->setGeometry(width() - em() - em(5), height() - em() - h, em(5), h);
    else
        m_refill->setGeometry(em(), height() - em() - h, width() - 2 * em(), h);
}

void Machine::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal e = em();
    auto vertical = [](const QRectF &r, const QColor &top, const QColor &bottom) {
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0, top);
        g.setColorAt(1, bottom);
        return g;
    };
    p.setPen(Qt::NoPen);
    p.setBrush(vertical(rect(), QColor(0x3a, 0x2d, 0x25), QColor(0x1f, 0x18, 0x13)));
    p.drawRoundedRect(rect(), e, e);

    // The screen.
    QFont mono = kit::font(1, QFont::Bold), small = kit::font(0.85);
#ifdef Q_OS_ANDROID
    const QString family = QStringLiteral("Droid Sans Mono");
#else
    const QString family = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
#endif
    mono.setFamily(family);
    small.setFamily(family);
    const qreal line1 = QFontMetricsF(mono).height(), line2 = QFontMetricsF(small).height();
    const QRectF screen(e, e, width() - 2 * e, line1 + line2 + 1.7 * e);
    p.setPen(QColor(0x3d, 0x4a, 0x3f));
    p.setBrush(QColor(0x0f, 0x14, 0x10));
    p.drawRoundedRect(screen, e / 2, e / 2);
    const QRectF in = screen.adjusted(e / 2, e / 2, -e / 2, -e / 2);
    const QColor green(0x9e, 0xf0, 0xb0);
    const QString seconds = m_state.busy || m_state.elapsed > 0 ? QStringLiteral("%1 s").arg(m_state.elapsed, 0, 'f', 1) : QString();
    p.setFont(mono);
    p.setPen(green);
    const qreal clock = QFontMetricsF(mono).horizontalAdvance(seconds) + e / 2;
    p.drawText(QRectF(in.left(), in.top(), in.width(), line1), Qt::AlignRight | Qt::AlignVCenter, seconds);
    p.drawText(QRectF(in.left(), in.top(), in.width() - clock, line1), Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetricsF(mono).elidedText(m_state.status, Qt::ElideRight, in.width() - clock));
    p.setFont(small);
    p.setPen(QColor(0x6f, 0xae, 0x80));
    p.drawText(QRectF(in.left(), in.top() + line1 + 0.2 * e, in.width(), line2), Qt::AlignLeft | Qt::AlignVCenter,
               QFontMetricsF(small).elidedText(m_state.detail, Qt::ElideRight, in.width()));
    p.setOpacity(m_state.busy ? 1 : 0.3);
    const QRectF bar(in.left(), in.bottom() - 0.25 * e, in.width(), 0.25 * e);
    p.fillRect(bar, QColor(0x1d, 0x2a, 0x21));
    p.fillRect(QRectF(bar.left(), bar.top(), bar.width() * m_state.progress, bar.height()), green);
    p.setOpacity(1);

    // The gauges, and Refill beside or under them.
    const qreal label = QFontMetricsF(small).height(), gaugesHeight = label + 0.55 * e;
    const qreal gaugesBottom = roomy() ? height() - e : m_refill->y() - 0.6 * e;
    const qreal gaugesRight = roomy() ? m_refill->x() - e : width() - e;
    const qreal gauge = (gaugesRight - 2 * e) / 2;
    int i = 0;
    for (const auto &[name, value] : {std::pair{tr("Water"), m_state.water}, {tr("Beans"), m_state.beans}}) {
        const QRectF r(e + i++ * (gauge + e), gaugesBottom - gaugesHeight, gauge, gaugesHeight);
        const bool low = value < 0.2;
        p.setPen(QColor(0xcb, 0xbf, 0xb3));
        p.drawText(r, Qt::AlignLeft | Qt::AlignTop, name);
        if (low)
            p.setPen(QColor(0xf8, 0x71, 0x71));
        p.drawText(r, Qt::AlignRight | Qt::AlignTop, QStringLiteral("%1%").arg(qRound(value * 100)));
        const QRectF track(r.left(), r.bottom() - 0.35 * e, r.width(), 0.35 * e);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x2a, 0x21, 0x1b));
        p.drawRoundedRect(track, track.height() / 2, track.height() / 2);
        p.setBrush(low ? QColor(0xef, 0x44, 0x44) : QColor(0xe0, 0xa9, 0x6d));
        p.drawRoundedRect(QRectF(track.left(), track.top(), track.width() * std::max(0.0, value), track.height()), track.height() / 2, track.height() / 2);
    }

    // The group head, the stream and the cup.
    const QRectF stage(e, screen.bottom() + 0.6 * e, width() - 2 * e, gaugesBottom - gaugesHeight - 0.8 * e - screen.bottom() - 0.6 * e);
    const qreal cx = stage.center().x();
    p.setPen(Qt::NoPen);
    const qreal headWidth = std::min(stage.width() * 0.5, 9 * e);
    const QRectF head(cx - headWidth / 2, stage.top(), headWidth, 1.4 * e);
    p.setBrush(vertical(head, QColor(0xb9, 0xb6, 0xb1), QColor(0x6e, 0x6b, 0x67)));
    p.drawRoundedRect(head, 0.3 * e, 0.3 * e);
    const QRectF filter(cx - headWidth * 0.35, head.bottom(), headWidth * 0.7, 0.8 * e);
    p.setBrush(QColor(0x1b, 0x19, 0x17));
    p.drawRoundedRect(QRectF(filter.right(), filter.center().y() - 0.25 * e, 2.5 * e, 0.5 * e), 0.25 * e, 0.25 * e);
    p.setBrush(QColor(0x3c, 0x39, 0x36));
    p.drawRoundedRect(filter, 0.2 * e, 0.2 * e);
    const QRectF tray(stage.left() + stage.width() * 0.1, stage.bottom() - 0.7 * e, stage.width() * 0.8, 0.7 * e);
    p.setBrush(QColor(0x4a, 0x44, 0x40));
    p.drawRoundedRect(tray, 0.2 * e, 0.2 * e);

    const qreal size = std::min(stage.width(), tray.top() - filter.bottom());
    const QRectF cup(cx - size / 2, tray.top() - size * 0.9, size, size); // the saucer sits on the tray
    paintCup(&p, cup, m_state.cup);
    if (m_state.stream.isValid()) {
        p.setPen(Qt::NoPen);
        p.setBrush(m_state.stream);
        p.setOpacity(0.95);
        const QRectF stream(cx - 0.15 * e, filter.bottom(), 0.3 * e, std::max(0.0, cup.top() + size * 0.75 - filter.bottom()));
        p.drawRoundedRect(stream, 0.15 * e, 0.15 * e);
    }
}
