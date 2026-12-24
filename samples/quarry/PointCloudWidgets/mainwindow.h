#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "scan.h"

#include <QMainWindow>

class Toast;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window. Wide: the steps (source, clean, mesh, export) at the left, the 3D view, and the
// readouts at the right; a little narrower, the readouts move under the steps. On a phone: the
// view on top and the steps in tabs below it.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    Scan *scan() const { return m_scan; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    enum Size { Phone, Medium, Wide };
    void arrange();
    void showTab(int tab);
    void readSettings();
    void showSettings();
    void showStats();
    void showBusy();
    void openFile();
    void saveAs(int kind);

    Ui::MainWindow *ui;
    Scan *m_scan;
    Toast *m_toast;
    Size m_size = Wide;
};
#endif // MAINWINDOW_H
