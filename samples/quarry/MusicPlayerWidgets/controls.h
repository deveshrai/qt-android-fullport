// The player's controls that Qt Widgets doesn't have: round icon buttons and the time bar.
#pragma once

#include <QAbstractButton>

// Plain, or filled white (play); a dot under it when it's on (shuffle, repeat). In a form: a
// QPushButton promoted to RoundButton, with its icon.
class RoundButton : public QAbstractButton
{
    Q_OBJECT
    Q_PROPERTY(bool filled READ isFilled WRITE setFilled)

public:
    explicit RoundButton(QWidget *parent = nullptr);
    bool isFilled() const { return m_filled; }
    void setFilled(bool filled);
    void setOn(bool on);
    void setSide(qreal em); // 2.6 unless told otherwise
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_filled = false, m_on = false;
    qreal m_side = 2.6;
};

// How far through, and where to go: tap or drag. In a form: a QWidget promoted to SeekBar.
class SeekBar : public QWidget
{
    Q_OBJECT

public:
    explicit SeekBar(QWidget *parent = nullptr);
    void setValue(double value); // 0 to 1; not while it's dragged
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void moved(double value);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    double at(double x) const;
    double m_value = 0, m_dragged = 0;
    bool m_dragging = false;
};
