#include "factslabel.h"

#include "kit.h"

#include <QPainter>

using kit::em;

FactsLabel::FactsLabel(QWidget *parent)
    : QWidget(parent)
{
    QSizePolicy p(QSizePolicy::Expanding, QSizePolicy::Fixed);
    p.setHeightForWidth(true);
    setSizePolicy(p);
    setMaximumWidth(em(22));
}

void FactsLabel::setFacts(const QVariantMap &totals, const QVariantList &lines)
{
    m_totals = totals;
    m_lines = lines;
    updateGeometry();
    update();
}

QSize FactsLabel::sizeHint() const { return {em(20), heightForWidth(em(20))}; }
int FactsLabel::heightForWidth(int width) const { return draw(nullptr, qMin(width, maximumWidth())); }

void FactsLabel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), Qt::white);
    p.setPen(QPen(Qt::black, 2));
    p.drawRect(rect().adjusted(1, 1, -1, -1));
    draw(&p, width());
}

int FactsLabel::draw(QPainter *p, int width) const
{
    const int left = em(0.6), w = width - 2 * left;
    int y = em(0.4);
    if (p)
        p->setPen(Qt::black);
    auto rule = [&](int thickness) {
        if (p)
            p->fillRect(left, y, w, thickness, Qt::black);
        y += thickness + 2;
    };
    auto text = [&](const QString &start, const QString &end, const QFont &startFont, const QFont &endFont, int indent = 0) {
        const int h = qMax(QFontMetrics(startFont).height(), QFontMetrics(endFont).height());
        if (p) {
            const QRect r(left, y, w, h);
            p->setFont(startFont);
            p->drawText(r.adjusted(indent, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, start);
            p->setFont(endFont);
            p->drawText(r, Qt::AlignRight | Qt::AlignVCenter, end);
        }
        y += h;
    };
    const QFont plain = kit::font(1), bold = kit::font(1, QFont::Bold);
    // "Nutrition Facts" as wide as the label.
    QFont title = kit::font(1.9, QFont::Black);
    const double wide = QFontMetricsF(title).horizontalAdvance(tr("Nutrition Facts"));
    title = kit::font(1.9 * qMin(1.3, w / wide), QFont::Black);
    text(tr("Nutrition Facts"), {}, title, plain);
    rule(1);
    text(tr("This meal, %1 g").arg(qRound(m_totals.value(QStringLiteral("grams")).toDouble())), {}, plain, plain);
    rule(em(0.5));
    text(tr("Calories"), QString::number(qRound(m_totals.value(QStringLiteral("kcal")).toDouble())), kit::font(1.5, QFont::Black), kit::font(1.9, QFont::Black));
    rule(3);
    text({}, tr("% Daily Value*"), plain, kit::font(0.85, QFont::Bold));
    for (const QVariant &v : m_lines) {
        const QVariantMap line = v.toMap();
        const QString name = line.value(QStringLiteral("name")).toString() + QLatin1Char(' '), amount = line.value(QStringLiteral("amount")).toString();
        const bool strong = line.value(QStringLiteral("bold")).toBool();
        const int indent = line.value(QStringLiteral("indent")).toBool() ? em() : 0;
        rule(1);
        if (p) { // the amount after the name, in plain type
            p->setFont(plain);
            p->drawText(QRect(left + indent + QFontMetrics(strong ? bold : plain).horizontalAdvance(name), y, w, QFontMetrics(bold).height()), Qt::AlignLeft | Qt::AlignVCenter, amount);
        }
        text(name, line.value(QStringLiteral("dv")).toString(), strong ? bold : plain, bold, indent);
    }
    y += 2;
    rule(em(0.4));
    const QString note = tr("* The % Daily Value tells you how much a nutrient in a serving contributes to a daily diet. 2,000 calories a day is used for general nutrition advice.");
    const QFont small = kit::font(0.75);
    const int h = QFontMetrics(small).boundingRect(QRect(0, 0, w, 10000), Qt::TextWordWrap, note).height();
    if (p) {
        p->setFont(small);
        p->drawText(QRect(left, y, w, h), Qt::TextWordWrap, note);
    }
    return y + h + em(0.5);
}
