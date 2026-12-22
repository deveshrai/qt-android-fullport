#include "widgets.h"

#include "money.h"

#include <QMap>
#include <QPainter>
#include <QPainterPath>
#include <QProgressBar>
#include <QVBoxLayout>

Card::Card(const QString &title, QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("card"));
    m_body = new QVBoxLayout(this);
    m_body->setContentsMargins(em(this) * 0.8, em(this) * 0.6, em(this) * 0.8, em(this) * 0.7);
    m_body->setSpacing(em(this) / 3);
    if (!title.isEmpty()) {
        auto t = new QLabel(title.toUpper());
        t->setObjectName(QStringLiteral("cardTitle"));
        m_body->addWidget(t);
    }
}

StatTile::StatTile(const QString &title, QWidget *parent)
    : Card(title, parent)
{
    m_value = new QLabel;
    m_value->setObjectName(QStringLiteral("statValue"));
    m_sub = new QLabel;
    m_sub->setObjectName(QStringLiteral("muted"));
    m_sub->setWordWrap(true);
    m_bar = new QProgressBar;
    m_bar->setTextVisible(false);
    m_bar->setMaximumHeight(em(this) / 3);
    m_bar->hide();
    body()->addWidget(m_value);
    body()->addWidget(m_bar);
    body()->addWidget(m_sub);
    body()->addStretch();
}

void StatTile::set(const QString &value, const QString &sub, int progress, const QColor &accent)
{
    m_value->setText(value);
    m_sub->setText(sub);
    m_bar->setVisible(progress >= 0);
    m_bar->setValue(std::min(progress, 100));
    m_value->setStyleSheet(accent.isValid() ? QStringLiteral("color: %1").arg(accent.name()) : QString());
}

BarChart::BarChart(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(em(this) * 8);
}

QSize BarChart::sizeHint() const { return QSize(em(this) * 20, em(this) * 10); }

void BarChart::setBars(const QList<QPair<QString, qint64>> &bars, std::function<QString(qint64)> label)
{
    m_bars = bars;
    m_label = std::move(label);
    update();
}

void BarChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (m_bars.isEmpty())
        return;
    const QFontMetrics fm = fontMetrics();
    qint64 top = 1;
    for (const auto &b : m_bars)
        top = std::max(top, b.second);
    const qreal labelH = fm.height() * 1.2, valueH = fm.height() * 1.1;
    const qreal plotH = height() - labelH - valueH;
    const qreal slot = qreal(width()) / m_bars.size();
    const qreal bar = std::min(slot * 0.55, fm.height() * 3.0);
    QFont small = font();
    if (small.pointSizeF() > 0) // Android's fonts are pixel-sized (pointSizeF() is -1)
        small.setPointSizeF(small.pointSizeF() * 0.8);
    else
        small.setPixelSize(qRound(small.pixelSize() * 0.8));
    for (int i = 0; i < m_bars.size(); ++i) {
        const qreal h = std::max(2.0, plotH * double(m_bars[i].second) / double(top));
        const qreal x = slot * i + (slot - bar) / 2;
        QPainterPath path;
        path.addRoundedRect(QRectF(x, valueH + plotH - h, bar, h), 4, 4);
        p.fillPath(path, i == m_bars.size() - 1 ? QColor(0x4f, 0x46, 0xe5) : QColor(0xa5, 0xb4, 0xfc));
        p.setPen(QColor(0x6b, 0x72, 0x80));
        p.setFont(font());
        p.drawText(QRectF(slot * i, height() - labelH, slot, labelH), Qt::AlignCenter, m_bars[i].first);
        if (m_bars[i].second && m_label) {
            p.setFont(small);
            p.drawText(QRectF(slot * i - slot, valueH + plotH - h - valueH, slot * 3, valueH), Qt::AlignHCenter | Qt::AlignBottom,
                       m_label(m_bars[i].second));
        }
    }
}

QString statusColor(const QString &s)
{
    if (s == u"Paid") return QStringLiteral("#059669");
    if (s == u"Overdue") return QStringLiteral("#dc2626");
    if (s == u"Sent") return QStringLiteral("#2563eb");
    return QStringLiteral("#6b7280");
}

Pill::Pill(QWidget *parent)
    : QLabel(parent)
{
    setAlignment(Qt::AlignCenter);
}

void Pill::setStatus(const QString &text)
{
    setText(text);
    setStyleSheet(QStringLiteral("QLabel { color: white; background: %1; border-radius: %2px; padding: 2px %3px; font-weight: 600; }")
                      .arg(statusColor(text)).arg(em(this) / 2).arg(em(this) / 2));
}

QString moneyByCurrency(const QMap<QString, qint64> &amounts, const QString &home)
{
    QStringList parts;
    if (amounts.contains(home) || amounts.isEmpty())
        parts << Money::format(amounts.value(home), home);
    for (auto it = amounts.begin(); it != amounts.end(); ++it)
        if (it.key() != home && it.value())
            parts << Money::format(it.value(), it.key());
    return parts.join(QStringLiteral(" · "));
}
