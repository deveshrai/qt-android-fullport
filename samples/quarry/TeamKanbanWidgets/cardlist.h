// A column's cards: a list view whose cards are painted by a delegate. A click or tap opens
// a card; dragging with a mouse, or holding a finger on it and then moving, carries it.
#pragma once

#include <QListView>
#include <QStyledItemDelegate>
#include <QVariantMap>

class QTimer;

namespace Theme {
inline const QColor column(0xeb, 0xed, 0xf0), late(0xdc, 0x26, 0x26), soon(0xd9, 0x77, 0x06), done(0x16, 0xa3, 0x4a);
inline QColor due(const QString &state, const QColor &otherwise) { return state == u"late" ? late : state == u"soon" ? soon : otherwise; }
}

class CardModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum { CardRole = Qt::UserRole };
    using QAbstractListModel::QAbstractListModel;
    void setCards(const QList<QVariantMap> &cards);
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_cards.size()); }
    QVariant data(const QModelIndex &index, int role) const override;

private:
    QList<QVariantMap> m_cards;
};

class CardDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void setCarried(const QString &id) { m_carried = id; } // drawn faint
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    int layOut(QPainter *painter, const QRect &rect, const QVariantMap &card) const; // the height; paints with a painter
    QString m_carried;
};

class CardList : public QListView
{
    Q_OBJECT
public:
    explicit CardList(QWidget *parent = nullptr);
    void setCards(const QList<QVariantMap> &cards);
    int rowAt(const QPoint &pos) const;   // where a card dropped here would land
    void setDropRow(int row);             // shows a line there; -1 none

signals:
    void opened(const QString &id);
    void carryStarted(const QVariantMap &card, const QPoint &globalPos);
    void carryMoved(const QPoint &globalPos);
    void carryEnded(bool dropped);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override { mousePressEvent(event); }
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void beginCarry();
    void endCarry(bool dropped);
    CardModel *m_model;
    CardDelegate *m_delegate;
    QTimer *m_hold;
    QPersistentModelIndex m_pressed;
    QPoint m_pressPos, m_lastPos; // global
    bool m_carrying = false, m_moved = false;
    int m_dropRow = -1;
};
