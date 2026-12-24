#ifndef MODELPAGE_H
#define MODELPAGE_H

#include <QScrollArea>

class Assistant;
class ModelCard;

namespace Ui {
class ModelPage;
}

// What answers: a model in the app, downloaded once, or a server's; and how freely.
class ModelPage : public QScrollArea
{
    Q_OBJECT

public:
    explicit ModelPage(QWidget *parent = nullptr);
    ~ModelPage() override;
    void setAssistant(Assistant *assistant);

private:
    void refresh();
    void showModels();

    Ui::ModelPage *ui;
    Assistant *m_assistant = nullptr;
    QList<ModelCard *> m_cards;
};
#endif // MODELPAGE_H
