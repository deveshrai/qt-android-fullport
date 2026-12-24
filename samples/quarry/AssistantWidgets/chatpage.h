#ifndef CHATPAGE_H
#define CHATPAGE_H

#include <QWidget>

class Assistant;
class MessageView;

namespace Ui {
class ChatPage;
}

// The conversation: its title (and the Plan, do, review switch), the messages, and where the
// next one is written. Empty, it says what the assistant can do.
class ChatPage : public QWidget
{
    Q_OBJECT

public:
    explicit ChatPage(QWidget *parent = nullptr);
    ~ChatPage() override;
    void setAssistant(Assistant *assistant);
    void setCompact(bool compact);            // on a phone
    void setPanelButton(bool shown, bool on); // Model & tools, where the panel isn't always there

signals:
    void panelWanted();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void refresh();
    void showMessage(int row);
    void rebuild();
    void send();
    void saveCode(const QString &code, const QString &language);

    Ui::ChatPage *ui;
    Assistant *m_assistant = nullptr;
    QList<MessageView *> m_messages;
    bool m_compact = false;
    bool m_following = true; // the answer as it's written, unless the person has scrolled up
};
#endif // CHATPAGE_H
