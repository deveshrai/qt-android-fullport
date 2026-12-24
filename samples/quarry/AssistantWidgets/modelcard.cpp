#include "modelcard.h"
#include "ui_modelcard.h"

using kit::em;

ModelCard::ModelCard(QWidget *parent)
    : Card(parent)
    , ui(new Ui::ModelCard)
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(0.9), em(0.8), em(0.9), em(0.8));
    ui->column->setSpacing(em(0.4));
    ui->nameRow->setStretch(0, 1);
    ui->name->setFont(kit::font(1, QFont::DemiBold));
    ui->inUse->setFont(kit::font(1, QFont::DemiBold));
    ui->inUse->setMinimumHeight(em(2)); // as high as the button that isn't there
    ui->size->setFont(kit::font(0.8));
    ui->detail->setFont(kit::font(0.88));
    for (QLabel *l : {ui->size, ui->detail, ui->percent})
        kit::setInk(l, kit::colors().muted);
    ui->progress->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(ui->action, &QPushButton::clicked, this, &ModelCard::pressed);
}

ModelCard::~ModelCard()
{
    delete ui;
}

void ModelCard::setModel(const QVariantMap &model)
{
    const int state = model.value(QStringLiteral("state")).toInt(); // 0 not here, 1 downloading, 2 here
    const bool active = model.value(QStringLiteral("active")).toBool();
    const double progress = model.value(QStringLiteral("progress")).toDouble();
    ui->name->setText(model.value(QStringLiteral("name")).toString());
    ui->size->setText(model.value(QStringLiteral("size")).toString());
    ui->detail->setText(model.value(QStringLiteral("detail")).toString());
    ui->progress->setVisible(state == 1);
    ui->progress->setValue(int(progress * 1000));
    ui->percent->setVisible(state == 1);
    ui->percent->setText(QStringLiteral("%1%").arg(qRound(progress * 100)));
    ui->inUse->setVisible(active);
    ui->action->setVisible(!active);
    ui->action->setText(state == 2 ? tr("Use") : state == 1 ? tr("Stop") : tr("Download"));
    setFill(active ? QColor(0x2a, 0x27, 0x50) : kit::colors().base, active ? kit::colors().accent : kit::colors().line);
}
