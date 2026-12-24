// The 2D graph of up to three functions of x: which functions, what part of the plane is
// shown, and painting them. The Qt Quick and the Qt Widgets version share it.
#pragma once

#include "expr.h"

#include <QPointF>
#include <QSizeF>
#include <QString>

#include <optional>

class QPainter;

class Graph
{
public:
    static constexpr int Functions = 3;
    void setFunction(int index, const QString &text);
    QString function(int index) const { return m_text[index]; }
    bool hasError(int index) const { return m_error[index]; }

    void resetView();
    void pan(const QPointF &pixels);
    void zoomAt(double factor, const QPointF &pos, const QSizeF &size); // what's at `pos` stays there
    void paint(QPainter *painter, const QSizeF &size) const;

private:
    QPointF toPlane(const QPointF &pos, const QSizeF &size) const;
    QString m_text[Functions];
    std::optional<expr::Node> m_expr[Functions];
    bool m_error[Functions] = {};
    double m_cx = 0, m_cy = 0, m_scale = 60; // the point in the middle, pixels per unit
};
