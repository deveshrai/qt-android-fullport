// A column: its name and card count (red past its limit), its cards, and a field to add one.
#pragma once

#include <QFrame>
#include <QVariantMap>

class CardList;
class ElideLabel;
class QLabel;
class QLineEdit;
class QToolButton;
class Store;

class KanbanColumn : public QFrame
{
    Q_OBJECT
public:
    KanbanColumn(Store *store, const QString &boardId, QWidget *parent = nullptr);
    void setColumn(const QVariantMap &column, const QList<QVariantMap> &shownCards, bool first, bool last);
    QString id() const { return m_column.value(QStringLiteral("id")).toString(); }
    CardList *list() const { return m_list; }
    int dropIndex(const QPoint &globalPos, const QString &carriedId) const; // in the column's whole list

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void showMenu();
    void edit();
    Store *m_store;
    QString m_boardId;
    QVariantMap m_column;
    QList<QVariantMap> m_shown;
    bool m_first = false, m_last = false;
    ElideLabel *m_name;
    QLabel *m_count;
    CardList *m_list;
    QLineEdit *m_add;
    QToolButton *m_menuButton;
};
