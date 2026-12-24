#include "tileview.h"

#include <QPainter>
#include <QPainterPath>
#include <QSlider>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using kit::em;

// --- Plot ---

Plot::Plot(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void Plot::showHistory(const QVariantList &values, const QColor &color)
{
    m_share = -1;
    m_color = color;
    m_values.clear();
    for (const QVariant &v : values)
        m_values << v.toDouble();
    update();
}

void Plot::showGauge(double share, const QString &text, const QColor &color)
{
    m_share = std::clamp(share, 0.0, 1.0);
    m_text = text;
    m_color = color;
    update();
}

void Plot::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (m_share >= 0) {
        const qreal pen = em(0.7), r = qMin(width() / 2.0, qreal(height())) - pen;
        const QPointF c(width() / 2.0, height() - em(0.35));
        const QRectF box(c.x() - r, c.y() - r, 2 * r, 2 * r);
        p.setPen(QPen(QColor(0x26, 0x32, 0x44), pen, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(box, 180 * 16, -180 * 16);
        p.setPen(QPen(m_color, pen, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(box, 180 * 16, int(-180 * 16 * m_share));
        p.setPen(Qt::white);
        p.setFont(kit::font(1.6, QFont::DemiBold));
        p.drawText(QRectF(0, 0, width(), height()), Qt::AlignHCenter | Qt::AlignBottom, m_text);
        return;
    }
    if (m_values.size() < 2)
        return;
    const auto [lo, hi] = std::minmax_element(m_values.cbegin(), m_values.cend());
    const double span = qMax(*hi - *lo, 1e-6);
    QPolygonF line;
    for (int i = 0; i < m_values.size(); ++i)
        line << QPointF(qreal(width()) * i / (m_values.size() - 1), height() - 2 - (m_values.at(i) - *lo) / span * (height() - 4));
    QPainterPath area;
    area.addPolygon(line);
    area.lineTo(width(), height());
    area.lineTo(0, height());
    area.closeSubpath();
    QColor fill = m_color;
    fill.setAlphaF(0.15f);
    p.fillPath(area, fill);
    p.setPen(QPen(m_color, 2));
    p.drawPolyline(line);
}

// --- TileView ---

TileView::TileView(QWidget *parent)
    : Card({}, parent), m_dot(new Dot(0.5)), m_big(kit::label({}, Qt::white, 2.2, QFont::DemiBold)), m_text(kit::wrapped({}, Qt::white, 1.8)),
      m_title(new ElideLabel({}, QColor(0xcb, 0xd5, 0xe1), 1, QFont::Bold)), m_alert(new ElideLabel({}, QColor(0xfc, 0xa5, 0xa5), 0.9)),
      m_topic(new ElideLabel({}, QColor(0x64, 0x74, 0x8b), 0.8)), m_plot(new Plot), m_switch(new Switch), m_slider(new QSlider(Qt::Horizontal))
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    body()->setContentsMargins(em(0.9), em(0.6), em(0.7), em(0.7));
    body()->setSpacing(em(0.2));
    m_topic->setElideMode(Qt::ElideMiddle);
    m_text->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_slider->setMinimumHeight(em(1.8));
    auto edit = new QToolButton;
    edit->setText(QStringLiteral("✏️"));
    edit->setToolTip(tr("Edit the tile"));

    auto head = new QHBoxLayout;
    head->addWidget(m_dot);
    head->addWidget(m_title, 1);
    head->addWidget(edit);
    auto big = new QHBoxLayout;
    big->addWidget(m_big, 1);
    big->addWidget(m_switch);
    body()->addLayout(head);
    body()->addWidget(m_alert);
    body()->addLayout(big);
    body()->addWidget(m_text, 1);
    body()->addWidget(m_plot, 1);
    body()->addWidget(m_slider);
    body()->addStretch(); // the topic stays at the bottom, whatever the kind
    body()->addWidget(m_topic);

    connect(edit, &QToolButton::clicked, this, &TileView::edit);
    connect(m_switch, &Switch::clicked, this, [this](bool on) { emit command(on); });
    connect(m_slider, &QSlider::sliderMoved, this, &TileView::showValue);
    connect(m_slider, &QSlider::sliderReleased, this, [this] { emit command(m_slider->value()); });
    connect(m_slider, &QSlider::actionTriggered, this, [this](int action) { // arrow keys, a click on the groove
        if (action != QAbstractSlider::SliderMove)
            emit command(m_slider->sliderPosition());
    });
}

QSize TileView::sizeHint() const { return {em(14), em(9.5)}; }

static QString number(double v) { return qAbs(v) >= 100 ? QString::number(qRound(v)) : QString::number(v, 'f', 1); }

void TileView::showValue(double value)
{
    const QString unit = m_tile.value(QStringLiteral("unit")).toString();
    m_big->setText(QString::number(qRound(value)) + QLatin1Char(' ') + unit);
}

void TileView::setTile(const QVariantMap &tile)
{
    m_tile = tile;
    const QString kind = tile.value(QStringLiteral("kind")).toString(), alert = tile.value(QStringLiteral("alert")).toString();
    const bool known = tile.contains(QStringLiteral("value")) && tile.value(QStringLiteral("value")).isValid();
    const double value = tile.value(QStringLiteral("value")).toDouble(), low = tile.value(QStringLiteral("low")).toDouble(),
                 high = tile.value(QStringLiteral("high")).toDouble();
    const QColor color(tile.value(QStringLiteral("color"), QStringLiteral("#38bdf8")).toString());
    const QString shown = known ? number(value) + QLatin1Char(' ') + tile.value(QStringLiteral("unit")).toString() : QStringLiteral("–");

    setFill(kit::colors().base, alert.isEmpty() ? kit::colors().line : QColor(0xef, 0x44, 0x44), alert.isEmpty() ? 1 : 2);
    m_dot->setColor(color);
    m_title->setText(tile.value(QStringLiteral("title")).toString());
    m_topic->setText(tile.value(QStringLiteral("topic")).toString());
    m_alert->setText(alert);
    m_alert->setVisible(!alert.isEmpty());
    m_big->setVisible(kind != u"gauge" && kind != u"text");
    m_plot->setVisible(kind == u"value" || kind == u"gauge");
    m_switch->setVisible(kind == u"switch");
    m_slider->setVisible(kind == u"slider");
    m_text->setVisible(kind == u"text");

    if (kind == u"gauge") {
        m_plot->showGauge(known ? (value - low) / qMax(1e-6, high - low) : 0, shown, color);
    } else if (kind == u"switch") {
        m_big->setText(!known ? shown : value > 0 ? tr("On") : tr("Off"));
        m_switch->setChecked(value > 0);
    } else if (kind == u"slider") {
        if (!m_slider->isSliderDown()) {
            m_slider->setRange(qRound(low), qRound(high));
            m_slider->setValue(qRound(value));
            if (known)
                showValue(value);
            else
                m_big->setText(shown);
        }
    } else if (kind == u"text") {
        const QString text = tile.value(QStringLiteral("text")).toString();
        m_text->setText(text.isEmpty() ? QStringLiteral("–") : text);
    } else {
        m_big->setText(shown);
        m_plot->showHistory(tile.value(QStringLiteral("history")).toList(), color);
    }
}
