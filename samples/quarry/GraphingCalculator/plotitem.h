// The 2D graph in a Qt Quick scene. Drag to pan, scroll or pinch to zoom, double-click to
// reset. graph.cpp does the work.
#pragma once

#include "graph.h"

#include <QQuickPaintedItem>

class PlotItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString fn1 READ fn1 WRITE setFn1 NOTIFY functionsChanged)
    Q_PROPERTY(QString fn2 READ fn2 WRITE setFn2 NOTIFY functionsChanged)
    Q_PROPERTY(QString fn3 READ fn3 WRITE setFn3 NOTIFY functionsChanged)
    Q_PROPERTY(QList<bool> errors READ errors NOTIFY functionsChanged) // which don't parse: their fields turn red

public:
    explicit PlotItem(QQuickItem *parent = nullptr);

    QString fn1() const { return m_graph.function(0); }
    QString fn2() const { return m_graph.function(1); }
    QString fn3() const { return m_graph.function(2); }
    void setFn1(const QString &t) { setFunction(0, t); }
    void setFn2(const QString &t) { setFunction(1, t); }
    void setFn3(const QString &t) { setFunction(2, t); }
    QList<bool> errors() const { return {m_graph.hasError(0), m_graph.hasError(1), m_graph.hasError(2)}; }

    Q_INVOKABLE void resetView();
    Q_INVOKABLE void zoomAt(qreal factor, qreal x, qreal y);

    void paint(QPainter *painter) override { m_graph.paint(painter, size()); }

signals:
    void functionsChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void setFunction(int index, const QString &text);
    Graph m_graph;
    QPointF m_last;
};
