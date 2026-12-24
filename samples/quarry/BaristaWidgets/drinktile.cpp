#include "drinktile.h"
#include "kit.h"

#include <QPainter>

using kit::em;

DrinkTile::DrinkTile(const Drink &drink, QWidget *parent)
    : QAbstractButton(parent), m_drink(drink)
{
    m_cup.saucer = false;
    setText(drink.name); // for screen readers
    setCheckable(true);
    setAutoExclusive(true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void DrinkTile::setOptions(const Options &options)
{
    m_cup.layers = Coffee::layersAt(Coffee::recipe(m_drink, options), 1, options);
    m_price = Coffee::money(Coffee::price(m_drink, options));
    update();
}

QSize DrinkTile::sizeHint() const { return {em(8), em(9.5)}; }
void DrinkTile::enterEvent(QEnterEvent *) { update(); }
void DrinkTile::leaveEvent(QEvent *) { update(); }

void DrinkTile::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor ink(0x3b, 0x2a, 0x20), accent(0xc2, 0x41, 0x0c);
    const int pen = isChecked() || hasFocus() ? 2 : 1;
    p.setPen(QPen(isChecked() ? accent : hasFocus() ? QColor(0xd6, 0xa4, 0x8a) : QColor(0xe7, 0xe1, 0xda), pen));
    p.setBrush(isChecked() ? QColor(0xff, 0xf7, 0xed) : underMouse() && isEnabled() ? QColor(0xfb, 0xf7, 0xf2) : QColor(Qt::white));
    const qreal in = pen / 2.0;
    p.drawRoundedRect(QRectF(rect()).adjusted(in, in, -in, -in), em(0.8), em(0.8));

    QRectF r = QRectF(rect()).adjusted(em(0.5), em(0.5), -em(0.5), -em(0.5));
    auto line = [&](const QString &text, const QFont &font, const QColor &color) {
        p.setFont(font);
        p.setPen(color);
        const qreal h = p.fontMetrics().height();
        p.drawText(QRectF(r.left(), r.bottom() - h, r.width(), h), Qt::AlignCenter,
                   p.fontMetrics().elidedText(text, Qt::ElideRight, int(r.width())));
        r.setBottom(r.bottom() - h);
    };
    line(m_price, kit::font(1, QFont::Bold), accent);
    line(m_drink.note, kit::font(0.78), QColor(0x8a, 0x7b, 0x6f));
    line(m_drink.name, kit::font(1, QFont::Bold), ink);
    paintCup(&p, r, m_cup);
}
