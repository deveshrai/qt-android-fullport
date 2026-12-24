#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class Hub;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window: a navigation rail on a wide screen, a bar along the bottom on a phone; the
// connection, always in view; a toast when an alert starts.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Hub *hub, QWidget *parent = nullptr);
    ~MainWindow() override;
    void showPage(int page); // 0 dashboard, 1 explorer, 2 alerts, 3 settings

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
