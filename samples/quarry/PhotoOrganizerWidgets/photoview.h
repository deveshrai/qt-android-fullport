// One photo, as big as there's room: its thumbnail at once, the full picture when it's read.
// A swipe, or a tap on its sides, asks for the next or the one before.
#pragma once

#include <QPixmap>
#include <QWidget>

class PhotoView : public QWidget
{
    Q_OBJECT

public:
    explicit PhotoView(QWidget *parent = nullptr);
    void setPhoto(const QString &path, const QString &thumb, int turns); // turned the app's quarter turns

signals:
    void stepped(int by);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QString m_path, m_thumb;
    int m_turns = 0;
    QPixmap m_full;
    QPointF m_pressed;
};
