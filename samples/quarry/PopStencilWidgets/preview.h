// What the studio makes, on screen: the picture in its view, the stencils side by side, the
// palettes to pick from, and a cover over it all while it works.
#pragma once

#include "pop.h"

#include <QAbstractButton>
#include <QListView>
#include <QPixmap>

class QStandardItemModel;
class Studio;

// The original, its subject or the pop art, as large as there's room.
class PictureView : public QWidget
{
    Q_OBJECT

public:
    explicit PictureView(QWidget *parent = nullptr);
    void setStudio(Studio *studio);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    Studio *m_studio = nullptr;
    QPixmap m_picture; // as last drawn; none: draw it again
    int m_view = -1;   // and in which view
};

// The stencils in a row that scrolls sideways, each on its sheet with the paint to spray.
class StencilView : public QListView
{
    Q_OBJECT

public:
    explicit StencilView(QWidget *parent = nullptr);
    void setStudio(Studio *studio);
    QSize cardSize() const;
    QPixmap sheet(int layer, const QSize &size);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void refresh();
    Studio *m_studio = nullptr;
    QStandardItemModel *m_layers;
    QHash<int, QPixmap> m_sheets;
};

// A palette: its background with its tones on it, and its name.
class PaletteButton : public QAbstractButton
{
    Q_OBJECT

public:
    explicit PaletteButton(QWidget *parent = nullptr);
    void setColors(const Pop::Palette &palette);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Pop::Palette m_colors{};
};

class BusyCover : public QWidget // dims what's under it, with a turning ring and a text
{
    Q_OBJECT

public:
    explicit BusyCover(QWidget *parent = nullptr);
    void show(const QString &text, bool overPicture);

protected:
    void paintEvent(QPaintEvent *event) override;
    void timerEvent(QTimerEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QString m_text;
    int m_timer = 0, m_angle = 0;
    bool m_overPicture = false;
};
