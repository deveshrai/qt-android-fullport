#ifndef PROJECTPAGE_H
#define PROJECTPAGE_H

#include <QScrollArea>

class Assistant;

namespace Ui {
class ProjectPage;
}

// The project assistant: a folder it may read to answer about the code there.
class ProjectPage : public QScrollArea
{
    Q_OBJECT

public:
    explicit ProjectPage(QWidget *parent = nullptr);
    ~ProjectPage() override;
    void setAssistant(Assistant *assistant);

signals:
    void asked(const QString &question); // one of the suggestions

private:
    void refresh();

    Ui::ProjectPage *ui;
    Assistant *m_assistant = nullptr;
};
#endif // PROJECTPAGE_H
