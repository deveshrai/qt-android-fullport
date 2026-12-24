// All boards as tiles, and a new board from a template.
#pragma once

#include "kit.h"

class QGridLayout;
class Store;

class BoardsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit BoardsPage(Store *store, QWidget *parent = nullptr);

signals:
    void open(const QString &id);

private:
    void refresh();
    void place();
    void newBoard();
    Store *m_store;
    QGridLayout *m_grid;
    QLabel *m_none;
    QList<QWidget *> m_tiles;
    int m_columns = 1;
};
