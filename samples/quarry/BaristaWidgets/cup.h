// A glass cup on its saucer: each layer between two fill levels follows the tapered walls and
// the rounded bottom; foam, cream and crema get soft waves; steam sways above.
#pragma once

#include "coffee.h"

class QPainter;
class QRectF;

struct CupState
{
    QList<Layer> layers;
    double steam = 0; // 0..1
    double phase = 0; // moves the waves and the steam
    bool saucer = true;
};

void paintCup(QPainter *painter, const QRectF &rect, const CupState &cup);
