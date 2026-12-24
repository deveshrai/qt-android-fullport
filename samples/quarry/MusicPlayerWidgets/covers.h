// Pictures of albums and shows: from inside an audio file, or a picture file. They're read on
// another thread and kept; until one is there (or when there is none) its two letters stand in
// on its color.
#pragma once

#include <QCache>
#include <QObject>
#include <QPixmap>
#include <QSet>
#include <QVariantMap>
#include <QWidget>

class Covers : public QObject
{
    Q_OBJECT

public:
    static Covers *instance();
    QPixmap pixmap(const QString &source, int side); // side in the screen's pixels; null: not yet
    // The picture, or its stand-in: from an item's "cover", "tint" and "letters".
    static void paint(QPainter *painter, const QRectF &rect, const QVariantMap &item);

signals:
    void ready(); // another picture was read

private:
    QCache<QString, QPixmap> m_pixmaps{64 * 1024}; // in KB
    QSet<QString> m_reading;
};

// One cover, square, as big as there's room. In a form: a QWidget promoted to CoverView.
class CoverView : public QWidget
{
    Q_OBJECT

public:
    explicit CoverView(QWidget *parent = nullptr);
    void setItem(const QVariantMap &item);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVariantMap m_item;
};
