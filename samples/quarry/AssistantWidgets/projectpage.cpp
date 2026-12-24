#include "projectpage.h"
#include "ui_projectpage.h"

#include "assistant.h"
#include "kit.h"

#include <QFileDialog>

using kit::em;

ProjectPage::ProjectPage(QWidget *parent)
    : QScrollArea(parent)
    , ui(new Ui::ProjectPage)
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->column->setSpacing(em(0.7));
    ui->folderColumn->setContentsMargins(em(0.8), em(0.7), em(0.8), em(0.7));
    ui->ideasColumn->setContentsMargins(0, 0, 0, 0);
    ui->ideasColumn->setSpacing(em(0.6));
    ui->folder->setElideMode(Qt::ElideLeft);
    kit::setInk(ui->projectNote, kit::colors().muted);
    kit::setInk(ui->summary, kit::colors().muted);
    kit::fingerScroll(this);
    for (QPushButton *idea : {ui->idea1, ui->idea2, ui->idea3})
        connect(idea, &QPushButton::clicked, this, [this, idea] { emit asked(idea->text()); });
}

ProjectPage::~ProjectPage()
{
    delete ui;
}

void ProjectPage::setAssistant(Assistant *assistant)
{
    m_assistant = assistant;
    connect(ui->choose, &QPushButton::clicked, this, [this] {
        const QUrl folder = QFileDialog::getExistingDirectoryUrl(window(), tr("Choose the project folder"));
        if (!folder.isEmpty())
            m_assistant->chooseProject(folder);
    });
    connect(ui->projectMode, &Switch::toggled, assistant, &Assistant::setProjectMode);
    connect(assistant, &Assistant::projectChanged, this, &ProjectPage::refresh);
    connect(assistant, &Assistant::busyChanged, this, &ProjectPage::refresh);
    refresh();
}

void ProjectPage::refresh()
{
    const QString folder = m_assistant->projectDir();
    ui->folder->setText(folder.isEmpty() ? tr("No folder") : folder);
    kit::setInk(ui->folder, folder.isEmpty() ? kit::colors().muted : kit::colors().ink);
    ui->projectMode->setChecked(m_assistant->projectMode());
    ui->summary->setText(m_assistant->projectSummary());
    ui->summary->setVisible(!ui->summary->text().isEmpty());
    ui->ideas->setVisible(m_assistant->projectMode());
    ui->ideas->setEnabled(!m_assistant->busy());
}
