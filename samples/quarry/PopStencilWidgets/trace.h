// Tones into smooth shapes. Layers nest the way a stencil is sprayed: the whole subject
// first in the lightest colour, then each darker part, so traced edges never leave gaps.
#pragma once

#include "pop.h"

#include <QPainterPath>
#include <QString>

namespace Trace {

struct Shape
{
    QPainterPath path; // odd-even: its outline and holes
    QString svg;       // the same, as an SVG path's d
};

struct Layer
{
    int tone = 0; // 1 is darkest
    QList<Shape> shapes;
    QPainterPath path() const; // all its shapes
};

struct Options
{
    int speckle = 12;    // pieces smaller than this (pixels) are dropped
    double corner = 60;  // turns sharper than this (degrees) stay corners
    double tolerance = 1.0; // how far (pixels) an outline may move to lose its stair steps
};

// Lightest layer first: layer k covers tones 1…k.
QList<Layer> trace(const Pop::Levels &levels, const Options &o = {});

QString picture(const Pop::Levels &lv, const Pop::Palette &p, const QList<Layer> &layers, bool background);
QString grid(const Pop::Levels &lv, const Pop::Palette *palettes[4], const QList<Layer> &layers);
QString stencil(const Pop::Levels &lv, const Layer &layer, const QColor &color, int index, int count);

} // namespace Trace
