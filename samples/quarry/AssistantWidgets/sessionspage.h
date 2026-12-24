#ifndef SESSIONSPAGE_H
#define SESSIONSPAGE_H

#include <QWidget>

class Assistant;
class QStandardItemModel;

namespace Ui {
class SessionsPage;
}

// The chats: the app's name, New chat, every chat kept (newest first), and what's answering.
class SessionsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SessionsPage(QWidget *parent = nullptr);
    ~SessionsPage() override;
    void setAssistant(Assistant *assistant);

signals:
    void opened(); // a chat was picked

private:
    void refresh();
    void showStatus();

    Ui::SessionsPage *ui;
    Assistant *m_assistant = nullptr;
    QStandardItemModel *m_chats;
};
#endif // SESSIONSPAGE_H
