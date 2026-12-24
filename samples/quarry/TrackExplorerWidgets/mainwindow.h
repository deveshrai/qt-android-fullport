#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class Library;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// Wide: the activities in a sidebar, the open one beside them, on a map or in 3D.
// Narrow: a page each, with a bar along the bottom.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Page { Activities, Map, Terrain, Settings };
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void openActivity(int index);
    void showPage(Page page);
    void setMarker(int point);
    Library *library() const { return m_library; }

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void arrange();
    Ui::MainWindow *ui;
    Library *m_library;
    bool m_wide = true;
};
#endif // MAINWINDOW_H
