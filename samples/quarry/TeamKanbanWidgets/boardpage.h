// One board: its columns side by side (one at a time, with tabs, on a phone), search and
// filters, and carrying cards between columns.
#pragma once

#include <QVariantMap>
#include <QWidget>

class Chip;
class Dot;
class ElideLabel;
class KanbanColumn;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QScrollArea;
class QTabBar;
class QToolButton;
class Store;

class BoardPage : public QWidget
{
    Q_OBJECT
public:
    explicit BoardPage(Store *store, QWidget *parent = nullptr);
    void setBoard(const QString &id);
    QString boardId() const { return m_boardId; }
    void setWide(bool wide);

signals:
    void back();
    void openCard(const QString &id);

private:
    void refresh();
    void showColumns();
    void carryTo(const QPoint &globalPos);
    bool shows(const QVariantMap &card) const;

    Store *m_store;
    QString m_boardId, m_myId;
    bool m_wide = true;
    Dot *m_dot;
    ElideLabel *m_name;
    QLineEdit *m_search;
    Chip *m_mine, *m_soon;
    QHBoxLayout *m_head, *m_columnsRow;
    QTabBar *m_tabs;
    QScrollArea *m_strip, *m_tabStrip;
    QList<KanbanColumn *> m_columns;

    // The card being carried, and where it would land.
    QLabel *m_ghost;
    QString m_carried;
    KanbanColumn *m_over = nullptr;
};
