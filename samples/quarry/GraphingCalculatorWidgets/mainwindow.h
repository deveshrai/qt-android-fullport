#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class Calculator;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window: the calculator beside the graph. On a phone one at a time, picked at the top.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void calculate(const QString &expression);
    void showSurface(const QString &function = {}); // empty: the one that's there

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void setMode(int mode); // 0 the 2D graph, 1 the 3D surface
    void placePanes();
    void about();

    Ui::MainWindow *ui;
    Calculator *m_calculator;
    bool m_wide = true;
};
#endif // MAINWINDOW_H
