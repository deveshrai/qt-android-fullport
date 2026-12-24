#include "modelpage.h"
#include "ui_modelpage.h"

#include "assistant.h"
#include "kit.h"
#include "modelcard.h"

using kit::em;

ModelPage::ModelPage(QWidget *parent)
    : QScrollArea(parent)
    , ui(new Ui::ModelPage)
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->column->setSpacing(em(0.8));
    for (QLayout *l : {static_cast<QLayout *>(ui->builtInColumn), static_cast<QLayout *>(ui->modelsColumn), static_cast<QLayout *>(ui->serverColumn)}) {
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(em(0.8));
    }
    for (QLabel *l : {ui->modelsNote, ui->temperatureNote})
        l->setFont(kit::font(0.8));
    for (QLabel *l : {ui->modelsNote, ui->temperatureNote, ui->serverNote})
        kit::setInk(l, kit::colors().muted);
    ui->engine->setItems({tr("Built in"), tr("Ollama"), tr("Server")});
    kit::fingerScroll(this);
}

ModelPage::~ModelPage()
{
    delete ui;
}

void ModelPage::setAssistant(Assistant *assistant)
{
    m_assistant = assistant;
    connect(ui->engine, &Segmented::chosen, assistant, &Assistant::setEngine);
    connect(ui->url, &QLineEdit::editingFinished, assistant, [this] { m_assistant->setServerUrl(ui->url->text()); });
    connect(ui->modelName, &QLineEdit::editingFinished, assistant, [this] { m_assistant->setServerModel(ui->modelName->text()); });
    connect(ui->test, &QPushButton::clicked, assistant, &Assistant::testServer);
    connect(ui->temperature, &QSlider::valueChanged, assistant, [this](int v) { m_assistant->setTemperature(v / 10.0); });
    connect(assistant, &Assistant::settingsChanged, this, &ModelPage::refresh);
    connect(assistant, &Assistant::serverStatusChanged, this, &ModelPage::refresh);
    connect(assistant, &Assistant::modelsChanged, this, &ModelPage::showModels);
    ui->modelsNote->setText(tr("GGUF models, run in the app by llama.cpp (no server, nothing sent anywhere). Kept in %1").arg(QString(assistant->modelsDir()).replace(QLatin1Char('/'), QStringLiteral("/\u200b"))));
    showModels();
    refresh();
}

void ModelPage::showModels()
{
    const QVariantList models = m_assistant->models();
    while (m_cards.size() < models.size()) {
        const int i = int(m_cards.size());
        m_cards << new ModelCard;
        ui->modelsColumn->addWidget(m_cards.last());
        connect(m_cards.last(), &ModelCard::pressed, m_assistant, [this, i] { m_assistant->modelAction(i); });
    }
    for (int i = 0; i < models.size(); ++i)
        m_cards.at(i)->setModel(models.at(i).toMap());
}

void ModelPage::refresh()
{
    const int engine = m_assistant->engine();
    ui->engine->setCurrent(engine);
    ui->builtIn->setVisible(engine == 0);
    ui->server->setVisible(engine != 0);
    ui->serverNote->setText(engine == 1 ? tr("Ollama on this computer or your network") : tr("Any OpenAI-compatible server, such as llama.cpp's llama-server or LM Studio"));
    if (!ui->url->hasFocus())
        ui->url->setText(m_assistant->serverUrl());
    if (!ui->modelName->hasFocus())
        ui->modelName->setText(m_assistant->serverModel());
    const QString status = m_assistant->serverStatus();
    ui->serverStatus->setText(status);
    kit::setInk(ui->serverStatus, status.startsWith(QLatin1String("Connected:")) ? QColor(0x34, 0xd3, 0x99) : kit::colors().muted);
    ui->temperature->setValue(qRound(m_assistant->temperature() * 10));
    ui->temperatureLabel->setText(tr("Temperature %1").arg(m_assistant->temperature(), 0, 'f', 1));
}
