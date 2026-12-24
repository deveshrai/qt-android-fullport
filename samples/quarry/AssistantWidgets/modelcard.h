#ifndef MODELCARD_H
#define MODELCARD_H

#include "kit.h"

#include <QVariantMap>

namespace Ui {
class ModelCard;
}

// A model for the built-in engine: what it is, and to download, stop or use it.
class ModelCard : public Card
{
    Q_OBJECT

public:
    explicit ModelCard(QWidget *parent = nullptr);
    ~ModelCard() override;
    void setModel(const QVariantMap &model); // one of Assistant::models()

signals:
    void pressed();

private:
    Ui::ModelCard *ui;
};
#endif // MODELCARD_H
