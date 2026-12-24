// The panel: the machine beside the menu and options on a wide screen, one over the other on
// a phone. Pick a drink, make it yours, Brew: the beans grind, each layer pours in turn, and
// the finished cup steams until it cools.
#pragma once

#include "coffee.h"
#include "ui_options.h"

#include <QElapsedTimer>
#include <QWidget>

class DrinkTile;
class Machine;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QTimer;
class ScrollPage;

class Window : public QWidget
{
    Q_OBJECT
public:
    explicit Window(QWidget *parent = nullptr);
    void pickDrink(const QString &name);
    void pickSize(const QString &name);
    void brew();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    enum Stage { Idle, Grinding, Pouring, Done };
    void tick();
    void optionsChanged(); // the menu's cups and prices, the summary
    void showMachine();
    bool busy() const { return m_stage == Grinding || m_stage == Pouring; }
    const Drink &drink() const { return Coffee::menu().at(m_drink); }

    Ui::OptionsForm m_form;
    Machine *m_machine;
    ScrollPage *m_panel;
    QHBoxLayout *m_row;
    QGridLayout *m_menu;
    QWidget *m_optionsBox;
    QList<DrinkTile *> m_tiles;
    QLabel *m_summary, *m_price;
    QPushButton *m_brew;
    QTimer *m_timer;
    QElapsedTimer m_clock;

    int m_drink = 3;
    Options m_options, m_brewOptions;
    Recipe m_recipe;
    Stage m_stage = Idle;
    QString m_note; // "Refill me"
    double m_elapsed = 0, m_progress = 0, m_steam = 0, m_phase = 0, m_water = 1, m_beans = 1;
    bool m_wide = true;
};
