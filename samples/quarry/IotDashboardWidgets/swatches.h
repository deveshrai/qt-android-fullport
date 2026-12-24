// A row of colors to pick from. In a form: a QWidget promoted to Swatches.
#pragma once

#include <QColor>
#include <QList>
#include <QWidget>

class Swatches : public QWidget
{
    Q_OBJECT
public:
    explicit Swatches(QWidget *parent = nullptr);
    void setCurrent(const QColor &color);
    QColor current() const { return m_current; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QRectF swatch(int i) const;
    QList<QColor> m_colors;
    QColor m_current;
};
