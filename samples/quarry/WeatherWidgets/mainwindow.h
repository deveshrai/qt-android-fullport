#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class PlacesPane;
class Service;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window: saved places (a sidebar on a wide screen, a page on a phone) and the pages, with
// tabs along the top.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(Service *service, QWidget *parent = nullptr);
    ~MainWindow() override;
    void showPage(const QString &name);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setWide(bool wide);
    void showError();

    Ui::MainWindow *ui;
    Service *m_service;
    PlacesPane *m_places;
    bool m_wide = true;
};
#endif // MAINWINDOW_H
