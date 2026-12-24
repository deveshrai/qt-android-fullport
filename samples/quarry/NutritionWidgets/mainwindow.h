#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class Nutrition;
class TodayPage;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window: a navigation rail on a wide screen, a bar along the bottom on a phone, and the
// pages.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Nutrition *nutrition, QWidget *parent = nullptr);
    ~MainWindow() override;
    void showPage(int page); // 0 today, 1 history, 2 plan, 3 foods, 4 goals
    void writeMeal(const QString &text);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    Ui::MainWindow *ui;
    TodayPage *m_today;
};
#endif // MAINWINDOW_H
