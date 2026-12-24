#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "library.h"

#include <QMainWindow>

class AlbumPicker;
class Toast;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window. Wide: a sidebar (Library, Albums, Duplicates, Settings) and the page. On a phone:
// the page, and the pages' bar along the bottom. The viewer opens over both.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Page { Photos, Albums, Duplicates, Settings };
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    Library *library() const { return m_library; }
    void showPage(int page);
    void openAlbum(int album);
    void openPhoto(int id, bool details = false);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void pickPage(int page); // by hand: the library again leaves its album
    void closeViewer();
    void arrange();

    Ui::MainWindow *ui;
    Library *m_library;
    AlbumPicker *m_picker;
    Toast *m_toast;
    bool m_wide = true;
};
#endif // MAINWINDOW_H
