#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class BoardPage;
class CardPanel;
class QStackedWidget;
class SettingsPage;
class Store;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window: navigation (a rail on a wide screen, a bar on a phone), the pages, and the
// card's panel over them.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Store *store, QWidget *parent = nullptr);
    ~MainWindow() override;
    void showPage(int page); // 0 boards, 1 my work, 2 settings
    void openBoard(const QString &id);
    void openCard(const QString &boardId, const QString &cardId);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    bool goBack(); // out of the card, or the board

    Ui::MainWindow *ui;
    QStackedWidget *m_boards; // all of them, or the open one
    BoardPage *m_board;
    CardPanel *m_panel;
    SettingsPage *m_settings;
};
#endif // MAINWINDOW_H
