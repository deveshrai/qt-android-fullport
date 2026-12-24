// The menu and what options do to it: recipes as layers, colors, price and summary.
#pragma once

#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>

enum class Liquid { None, Espresso, Crema, Water, Milk, Foam, Chocolate, Cream };

struct Pour // a liquid and its share of the cup
{
    Liquid liquid;
    double share;
};
using Recipe = QList<Pour>;

struct Drink
{
    QString name, note;
    double price;
    Recipe layers;
};

struct Options
{
    int size = 1;        // small, medium, large
    int strength = 3;    // 1..5
    int milk = 0;        // whole, oat, almond, skimmed, none
    int temperature = 72;
    int sugar = 0;
    bool extraShot = false;
};

struct Layer // what's in the cup: a color between two fill levels, 0..1
{
    double from, to;
    QColor color;
    bool wavy;
};

namespace Coffee {
const QList<Drink> &menu();
QStringList sizes();
QStringList strengths();
QStringList milks();
double sizeFactor(int size);
bool hasMilk(const Drink &drink);
QColor color(Liquid liquid, const Options &options);
Recipe recipe(const Drink &drink, const Options &options);
QList<Layer> layersAt(const Recipe &recipe, double progress, const Options &options); // after `progress` (0..1) has poured
Liquid pouring(const Recipe &recipe, double progress);
QString stepName(Liquid liquid);
double price(const Drink &drink, const Options &options);
QString money(double euros);
QString summary(const Drink &drink, const Options &options);
}
