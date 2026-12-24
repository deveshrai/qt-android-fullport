// The window: navigation (a rail on a wide screen, a bar on a phone), the pages, and the
// card's panel over them.
#pragma once

#include "kit.h"

class BoardPage;
class CardPanel;
class QStackedWidget;
class SettingsPage;
class Store;

class Window : public Shell
{
    Q_OBJECT
public:
    explicit Window(Store *store, QWidget *parent = nullptr);
    void openBoard(const QString &id);
    void openCard(const QString &boardId, const QString &cardId);

protected:
    bool goBack() override;

private:
    QStackedWidget *m_boards; // all of them, or the open one
    BoardPage *m_board;
    CardPanel *m_panel;
    SettingsPage *m_settings;
};
