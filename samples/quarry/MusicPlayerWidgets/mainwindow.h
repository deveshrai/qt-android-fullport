#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "music.h"

#include <QMainWindow>

class Toast;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window. Wide: a sidebar, the page, and the mini player under it. On a phone: the page,
// the mini player, and the pages' bar along the bottom. Now Playing opens over everything.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Page { Albums, Songs, Podcasts, Settings };
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    Music *music() const { return m_music; }
    void showPage(int page);  // the same again: out of its album or show
    void showNow(bool open);  // Now Playing

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void arrange();

    Ui::MainWindow *ui;
    Music *m_music;
    Toast *m_toast;
    bool m_wide = true;
};
#endif // MAINWINDOW_H
