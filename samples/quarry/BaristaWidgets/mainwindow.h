#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "coffee.h"

#include <QElapsedTimer>
#include <QMainWindow>

class DrinkTile;
class QTimer;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The panel: the machine beside the menu and options on a wide screen, one over the other on
// a phone. Pick a drink, make it yours, Brew: the beans grind, each layer pours in turn, and
// the finished cup steams until it cools.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void pickDrink(const QString &name);
    void pickSize(const QString &name);
    void brew();

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    enum Stage { Idle, Grinding, Pouring, Done };
    void tick();
    void optionsChanged(); // the menu's cups and prices, the summary
    void showMachine();
    void placeMenu(); // as many tiles across as fit
    bool busy() const { return m_stage == Grinding || m_stage == Pouring; }
    const Drink &drink() const { return Coffee::menu().at(m_drink); }

    Ui::MainWindow *ui;
    QList<DrinkTile *> m_tiles;
    QTimer *m_timer;
    QElapsedTimer m_clock;

    int m_drink = 3;
    Options m_options, m_brewOptions;
    Recipe m_recipe;
    Stage m_stage = Idle;
    QString m_note; // "Refill me"
    double m_elapsed = 0, m_progress = 0, m_steam = 0, m_phase = 0, m_water = 1, m_beans = 1;
    bool m_wide = true;
    int m_columns = 0;
};
#endif // MAINWINDOW_H
