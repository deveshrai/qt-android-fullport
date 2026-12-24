#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "assistant.h"

#include <QMainWindow>

class Toast;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The window, in three layouts of the same parts. A phone: one page at a time (Chat, Chats,
// Model, Tools, Project) and their bar. Wide: the chats beside the chat; Model & tools takes the
// chats' place when asked for. Roomy: chats, the chat, and Model, Tools and Project side by side.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Page { Chat, Chats, Model, Tools, Project };
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    Assistant *assistant() const { return m_assistant; }
    void showPage(int page);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    enum Size { Phone, Wide, Roomy };
    void arrange();

    Ui::MainWindow *ui;
    Assistant *m_assistant;
    Toast *m_toast;
    Size m_size = Roomy;
    int m_page = Chat; // a phone's
    bool m_panelOpen = false;
};
#endif // MAINWINDOW_H
