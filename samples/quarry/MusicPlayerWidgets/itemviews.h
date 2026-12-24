// Lists of songs, episodes, albums and shows: one model for all of them (the player describes
// each item as a map of what to show) and a delegate for each way of drawing one.
#pragma once

#include <QAbstractListModel>
#include <QListView>
#include <QStyledItemDelegate>
#include <QVariantList>

class ItemModel : public QAbstractListModel
{
    Q_OBJECT

public:
    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_items.size()); }
    QVariant data(const QModelIndex &index, int role) const override; // UserRole: the item's map
    void setItems(const QVariantList &items);                        // does nothing if they're the same

private:
    QVariantList m_items;
};

// A list as high as its rows, for a page that scrolls as a whole.
class LongList : public QListView
{
    Q_OBJECT

public:
    explicit LongList(QWidget *parent = nullptr);
    void setModel(QAbstractItemModel *model) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return {50, sizeHint().height()}; }

protected:
    void resizeEvent(QResizeEvent *event) override;
};

// Covers in columns: as many as fit, at least two.
class TileView : public QListView
{
    Q_OBJECT

public:
    explicit TileView(QWidget *parent = nullptr);
    void setTileWidth(int width) { m_wish = width; fitColumns(); }

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void fitColumns();
    int m_wish = 100;
};

class TileDelegate : public QStyledItemDelegate // for TileView: the cover, the title, and another of the item's texts
{
    Q_OBJECT

public:
    explicit TileDelegate(const char *second, QObject *parent = nullptr) : QStyledItemDelegate(parent), m_second(second) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    const char *m_second;
};

class TrackDelegate : public QStyledItemDelegate // with its cover, or its number in the album
{
    Q_OBJECT

public:
    explicit TrackDelegate(bool cover, QObject *parent = nullptr) : QStyledItemDelegate(parent), m_cover(cover) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    bool m_cover;
};

// An episode: its date and length, title and notes. At the right: download it, and mark it
// heard or not.
class EpisodeDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

signals:
    void play(int episode);
    void download(int episode);
    void mark(int episode);

protected:
    bool editorEvent(QEvent *event, QAbstractItemModel *model, const QStyleOptionViewItem &option, const QModelIndex &index) override;

private:
    static QRect side(const QRect &row); // the actions' column
};
