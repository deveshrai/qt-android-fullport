#ifndef TOOLSPAGE_H
#define TOOLSPAGE_H

#include <QScrollArea>

class Assistant;
class QLabel;
class Switch;

namespace Ui {
class ToolsPage;
}

// The tools the model may call, and the MCP servers that bring more.
class ToolsPage : public QScrollArea
{
    Q_OBJECT

public:
    explicit ToolsPage(QWidget *parent = nullptr);
    ~ToolsPage() override;
    void setAssistant(Assistant *assistant);

private:
    void refresh();
    void addServer();

    Ui::ToolsPage *ui;
    Assistant *m_assistant = nullptr;
    QStringList m_shown;        // the tools with a row
    QList<Switch *> m_switches; // theirs
};
#endif // TOOLSPAGE_H
