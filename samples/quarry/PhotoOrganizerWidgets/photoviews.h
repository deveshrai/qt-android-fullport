// The views of photos: the library's grid (a heading per month and rows of photos), albums as
// tiles, and the copies with their Keep boxes. Library has the models' contents.
#pragma once

#include <QAbstractListModel>
#include <QListView>
#include <QStyledItemDelegate>
#include <QVariantList>

class Library;
class QTimer;

// The grid: a list of PhotoRows' rows, each painted as a heading or as photos side by side.
class PhotoGrid : public QListView
{
    Q_OBJECT

public:
    explicit PhotoGrid(QWidget *parent = nullptr);
    void setLibrary(Library *library);
    void setWide(bool wide); // as many photos of about 10 em as fit; else three across
    int cellSide() const { return m_cell; }
    static int gap();

signals:
    void opened(int id);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void fitColumns();
    int photoAt(const QPoint &pos) const; // -1: none
    Library *m_library = nullptr;
    QTimer *m_hold; // held down: starts picking
    QPoint m_pressedAt;
    int m_pressed = -1, m_cell = 100;
    bool m_wide = true;
};

class PhotoRowDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    PhotoRowDelegate(PhotoGrid *grid, Library *library) : QStyledItemDelegate(grid), m_grid(grid), m_library(library) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    PhotoGrid *m_grid;
    Library *m_library;
};

// Any list of maps as a model: UserRole is an item's map.
class ItemModel : public QAbstractListModel
{
    Q_OBJECT

public:
    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_items.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    void setItems(const QVariantList &items);

private:
    QVariantList m_items;
};

class AlbumView : public QListView // tiles in columns
{
    Q_OBJECT

public:
    explicit AlbumView(QWidget *parent = nullptr);
    void setWide(bool wide);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void fitColumns();
    bool m_wide = true;
};

class AlbumDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

class CopyDelegate : public QStyledItemDelegate // a file, with whether to keep it
{
    Q_OBJECT

public:
    explicit CopyDelegate(QAbstractItemView *view) : QStyledItemDelegate(view) {}
    void setLibrary(Library *library) { m_library = library; }
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    Library *m_library = nullptr;
};
