// My work: every card I'm on across all boards (not in a board's last column), by when it's due.
#pragma once

#include "kit.h"

class Store;

class WorkPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit WorkPage(Store *store, QWidget *parent = nullptr);

signals:
    void openCard(const QString &boardId, const QString &cardId);

private:
    void refresh();
    Store *m_store;
    QLabel *m_intro;
    QVBoxLayout *m_groups;
};
