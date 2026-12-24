#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "studio.h"

#include <QMainWindow>

class PaletteButton;
class Toast;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window. Wide: the settings in a sidebar beside the picture. On a phone: the picture with
// its views as tabs, the settings below it, and Export along the bottom.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    Studio *studio() const { return m_studio; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    enum Size { Phone, Medium, Wide }; // Wide: the exports fit beside the views
    void arrange();
    void showSettings();
    void showPicture();
    void showMade();
    void openPicture();
    QList<PaletteButton *> styles() const;

    Ui::MainWindow *ui;
    Studio *m_studio;
    Toast *m_toast;
    Size m_size = Wide;
};
#endif // MAINWINDOW_H
