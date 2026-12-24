#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "designer.h"

#include <QMainWindow>

class Toast;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window. Wide: the inputs at the left, the nozzle (its profile, in 3D, or the flow in it)
// and the readouts at the right; a little narrower, the readouts move under the inputs. On a
// phone: the nozzle on top and the rest in tabs below it.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    Designer *designer() const { return m_designer; }
    void setInputs(const Designer::Inputs &inputs); // into the form, which passes them on
    void showView(int view);                        // 0 profile, 1 3D, 2 flow

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    enum Size { Phone, Medium, Wide };
    void arrange();
    void showTab(int tab);
    void readInputs();
    void showDesign();
    void saveAs(const QString &kind);

    Ui::MainWindow *ui;
    Designer *m_designer;
    Toast *m_toast;
    Size m_size = Wide;
    bool m_filling = false;
};
#endif // MAINWINDOW_H
