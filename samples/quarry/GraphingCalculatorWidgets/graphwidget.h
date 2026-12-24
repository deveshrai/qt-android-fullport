// The 2D graph as a widget. Drag to pan, scroll or pinch to zoom, double-click to reset.
// In mainwindow.ui it's a QWidget promoted to GraphWidget; graph.cpp does the work.
#pragma once

#include "graph.h"

#include <QWidget>

class GraphWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GraphWidget(QWidget *parent = nullptr);
    bool setFunction(int index, const QString &text); // false: it doesn't parse
    void resetView();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool event(QEvent *event) override;

private:
    Graph m_graph;
    QPointF m_last;
    bool m_pinching = false;
};
