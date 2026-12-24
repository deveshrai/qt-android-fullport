// The watchlist: a model with the latest prices, and two ways to show it: rows in the
// sidebar, and chips in a strip on a phone.
#pragma once

#include <QAbstractListModel>
#include <QStyledItemDelegate>
#include <QVariantMap>

class WatchModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum { SymbolRole = Qt::UserRole, QuoteRole };
    explicit WatchModel(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_items.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    void setQuote(const QString &symbol, const QVariantMap &quote);
    QModelIndex indexOf(const QString &symbol) const;

private:
    struct Item
    {
        QString symbol, name;
        QVariantMap quote;
    };
    QList<Item> m_items;
};

class WatchRowDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};

class WatchChipDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
};
