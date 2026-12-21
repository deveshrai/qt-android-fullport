// The plot: a 2D graph of up to three functions of x, or a 3D surface z = f(x, y).
// Drag to pan (2D) or turn (3D), scroll or pinch to zoom, double-click to reset.
#pragma once

#include "expr.h"

#include <QQuickPaintedItem>
#include <QVariantList>

#include <optional>

class PlotItem : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged) // 0: 2D graph, 1: 3D surface
    Q_PROPERTY(QString fn1 READ fn1 WRITE setFn1 NOTIFY functionsChanged)
    Q_PROPERTY(QString fn2 READ fn2 WRITE setFn2 NOTIFY functionsChanged)
    Q_PROPERTY(QString fn3 READ fn3 WRITE setFn3 NOTIFY functionsChanged)
    Q_PROPERTY(QString fnZ READ fnZ WRITE setFnZ NOTIFY functionsChanged)
    // Which of fn1, fn2, fn3, fnZ don't parse (their fields turn red).
    Q_PROPERTY(QVariantList errors READ errors NOTIFY functionsChanged)

public:
    explicit PlotItem(QQuickItem *parent = nullptr);

    int mode() const { return m_mode; }
    void setMode(int mode);
    QString fn1() const { return m_text[0]; }
    QString fn2() const { return m_text[1]; }
    QString fn3() const { return m_text[2]; }
    QString fnZ() const { return m_text[3]; }
    void setFn1(const QString &t) { setFunction(0, t); }
    void setFn2(const QString &t) { setFunction(1, t); }
    void setFn3(const QString &t) { setFunction(2, t); }
    void setFnZ(const QString &t) { setFunction(3, t); }
    QVariantList errors() const;

    Q_INVOKABLE void resetView();
    // Zoom by `factor` about the point (x, y) of the item (pinch, keys).
    Q_INVOKABLE void zoomAt(qreal factor, qreal x, qreal y);

    void paint(QPainter *painter) override;

signals:
    void modeChanged();
    void functionsChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;

private:
    struct View2D
    {
        double cx = 0, cy = 0, scale = 60; // the point at the centre, points per unit
    };
    struct View3D
    {
        double yaw = -0.75, pitch = 0.55, zoom = 1, range = 6;
    };

    void setFunction(int index, const QString &text);
    void paint2D(QPainter *p);
    void paint3D(QPainter *p);

    int m_mode = 0;
    QString m_text[4];
    std::optional<expr::Node> m_expr[4];
    bool m_error[4] = {};
    View2D m_view2d;
    View3D m_view3d;
    QPointF m_last; // where the mouse was at the last press, move or hover
};
