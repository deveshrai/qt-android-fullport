#include "coffee.h"

#include <QCoreApplication>

#include <algorithm>

static QString tr(const char *text) { return QCoreApplication::translate("Coffee", text); }

const QList<Drink> &Coffee::menu()
{
    using L = Liquid;
    static const QList<Drink> drinks = {
        {tr("Espresso"), tr("short and intense"), 2.20, {{L::Espresso, 0.28}, {L::Crema, 0.06}}},
        {tr("Doppio"), tr("a double shot"), 2.80, {{L::Espresso, 0.46}, {L::Crema, 0.07}}},
        {tr("Americano"), tr("espresso, hot water"), 2.90, {{L::Water, 0.78}, {L::Crema, 0.05}}},
        {tr("Cappuccino"), tr("espresso, milk, foam"), 3.40, {{L::Espresso, 0.28}, {L::Milk, 0.30}, {L::Foam, 0.30}}},
        {tr("Latte"), tr("lots of milk"), 3.60, {{L::Espresso, 0.22}, {L::Milk, 0.56}, {L::Foam, 0.12}}},
        {tr("Flat White"), tr("velvety microfoam"), 3.50, {{L::Espresso, 0.32}, {L::Milk, 0.44}, {L::Foam, 0.07}}},
        {tr("Macchiato"), tr("espresso, a cap of foam"), 2.70, {{L::Espresso, 0.32}, {L::Foam, 0.16}}},
        {tr("Mocha"), tr("chocolate, espresso, cream"), 3.90,
         {{L::Chocolate, 0.16}, {L::Espresso, 0.24}, {L::Milk, 0.32}, {L::Cream, 0.16}}}};
    return drinks;
}

QStringList Coffee::sizes() { return {tr("Small"), tr("Medium"), tr("Large")}; }
QStringList Coffee::strengths() { return {tr("mild"), tr("smooth"), tr("balanced"), tr("strong"), tr("very strong")}; }
QStringList Coffee::milks() { return {tr("Whole"), tr("Oat"), tr("Almond"), tr("Skimmed"), tr("None")}; }

double Coffee::sizeFactor(int size) { return size == 0 ? 0.78 : size == 2 ? 1.14 : 1.0; }

static const int kNoMilk = 4;
static bool isMilk(Liquid l) { return l == Liquid::Milk || l == Liquid::Foam; }
static bool isWavy(Liquid l) { return l == Liquid::Foam || l == Liquid::Cream || l == Liquid::Crema; }

bool Coffee::hasMilk(const Drink &drink)
{
    return std::any_of(drink.layers.begin(), drink.layers.end(), [](const Pour &p) { return isMilk(p.liquid); });
}

// Stronger coffee is darker; oat and almond milk are creamier in color.
QColor Coffee::color(Liquid liquid, const Options &o)
{
    const double dark = (std::clamp(o.strength, 1, 5) - 3) * 0.08;
    auto shade = [dark](int r, int g, int b) { return QColor(qRound(r * (1 - dark)), qRound(g * (1 - dark)), qRound(b * (1 - dark))); };
    static const QColor tints[] = {{255, 255, 255}, {250, 236, 214}, {246, 232, 218}, {246, 248, 252}, {255, 255, 255}};
    const QColor t = tints[o.milk];
    auto tint = [t](int r, int g, int b) { return QColor(r * t.red() / 255, g * t.green() / 255, b * t.blue() / 255); };
    switch (liquid) {
    case Liquid::Espresso: return shade(0x3b, 0x20, 0x14);
    case Liquid::Crema: return shade(0xc4, 0x84, 0x48);
    case Liquid::Water: return shade(0x5a, 0x33, 0x1e);
    case Liquid::Milk: return tint(0xe9, 0xd6, 0xc0);
    case Liquid::Foam: return tint(0xfb, 0xf3, 0xe8);
    case Liquid::Chocolate: return QColor(0x5a, 0x2e, 0x1a);
    case Liquid::Cream: return QColor(0xff, 0xfa, 0xf2);
    case Liquid::None: break;
    }
    return Qt::transparent;
}

static double total(const Recipe &recipe)
{
    double sum = 0;
    for (const Pour &p : recipe)
        sum += p.share;
    return sum;
}

// The layers this drink pours with these options.
Recipe Coffee::recipe(const Drink &drink, const Options &o)
{
    Recipe out;
    for (const Pour &p : drink.layers) {
        if (o.milk == kNoMilk && p.liquid == Liquid::Foam) // no milk: no foam,
            continue;
        out.append({o.milk == kNoMilk && p.liquid == Liquid::Milk ? Liquid::Water : p.liquid, p.share}); // and water for milk
    }
    if (o.extraShot) {
        auto coffee = std::find_if(out.begin(), out.end(), [](const Pour &p) { return p.liquid == Liquid::Espresso || p.liquid == Liquid::Water; });
        if (coffee != out.end())
            coffee->share += 0.1;
    }
    const double scale = sizeFactor(o.size), sum = total(out) * scale;
    const double fit = sum > 0.96 ? 0.96 / sum : 1;
    for (Pour &p : out)
        p.share *= scale * fit;
    return out;
}

QList<Layer> Coffee::layersAt(const Recipe &recipe, double progress, const Options &o)
{
    const double poured = total(recipe) * std::clamp(progress, 0.0, 1.0);
    double at = 0;
    QList<Layer> out;
    for (const Pour &p : recipe) {
        const double to = std::min(at + p.share, poured);
        if (to > at)
            out.append({at, to, color(p.liquid, o), isWavy(p.liquid)});
        at += p.share;
    }
    return out;
}

Liquid Coffee::pouring(const Recipe &recipe, double progress)
{
    const double poured = progress * total(recipe);
    double at = 0;
    for (const Pour &p : recipe) {
        at += p.share;
        if (poured < at)
            return p.liquid;
    }
    return Liquid::None;
}

QString Coffee::stepName(Liquid liquid)
{
    switch (liquid) {
    case Liquid::Espresso: return tr("Pulling the shot");
    case Liquid::Crema: return tr("Crema forming");
    case Liquid::Water: return tr("Adding hot water");
    case Liquid::Milk: return tr("Steaming the milk");
    case Liquid::Foam: return tr("Spooning the foam");
    case Liquid::Chocolate: return tr("Melting chocolate");
    case Liquid::Cream: return tr("Topping with cream");
    case Liquid::None: break;
    }
    return {};
}

double Coffee::price(const Drink &drink, const Options &o)
{
    static const double sizes[] = {-0.40, 0, 0.60};
    return drink.price + sizes[o.size] + (o.extraShot ? 0.60 : 0) + ((o.milk == 1 || o.milk == 2) && hasMilk(drink) ? 0.40 : 0);
}

QString Coffee::money(double euros) { return QStringLiteral("€%1").arg(euros, 0, 'f', 2); }

QString Coffee::summary(const Drink &drink, const Options &o)
{
    QStringList parts{sizes().at(o.size) + QLatin1Char(' ') + drink.name.toLower(), strengths().at(o.strength - 1)};
    if (hasMilk(drink))
        parts << (o.milk == kNoMilk ? tr("no milk") : tr("%1 milk").arg(milks().at(o.milk).toLower()));
    parts << QStringLiteral("%1°C").arg(o.temperature);
    if (o.extraShot)
        parts << tr("extra shot");
    if (o.sugar > 0)
        parts << (o.sugar == 1 ? tr("1 sugar") : tr("%1 sugars").arg(o.sugar));
    return parts.join(QStringLiteral(" · "));
}
