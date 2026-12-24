#include "toolspage.h"
#include "ui_toolspage.h"

#include "assistant.h"
#include "kit.h"

#include <QSignalBlocker>

using kit::em;

ToolsPage::ToolsPage(QWidget *parent)
    : QScrollArea(parent)
    , ui(new Ui::ToolsPage)
{
    ui->setupUi(this);
    ui->column->setContentsMargins(em(), em(), em(), em());
    ui->column->setSpacing(em(0.6));
    for (QVBoxLayout *l : {ui->toolsColumn, ui->serversColumn}) {
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(em(0.6));
    }
    ui->serversNote->setFont(kit::font(0.85));
    kit::setInk(ui->serversNote, kit::colors().muted);
    kit::fingerScroll(this);
    connect(ui->add, &QPushButton::clicked, this, &ToolsPage::addServer);
    connect(ui->address, &QLineEdit::returnPressed, this, &ToolsPage::addServer);
}

ToolsPage::~ToolsPage()
{
    delete ui;
}

void ToolsPage::setAssistant(Assistant *assistant)
{
    m_assistant = assistant;
    if (assistant->canSpawn()) {
        ui->serversNote->setText(tr("Their tools join the model's. An HTTP address (http://…/mcp, and a token after a space if it needs one), or a command to start."));
        ui->address->setPlaceholderText(tr("http://…/mcp, or a command"));
    }
    connect(assistant, &Assistant::toolsChanged, this, &ToolsPage::refresh);
    refresh();
}

void ToolsPage::addServer()
{
    if (ui->address->text().trimmed().isEmpty())
        return;
    m_assistant->addServer(ui->address->text());
    ui->address->clear();
}

// A card with a title, something at its right, and a line under them.
static Card *makeRow(const QString &title, const QString &note, const QString &detail, QWidget *action)
{
    auto card = new Card;
    card->body()->setContentsMargins(em(0.9), em(0.6), em(0.7), em(0.6));
    auto row = new QHBoxLayout;
    auto texts = new QVBoxLayout;
    auto head = new QHBoxLayout;
    texts->setSpacing(em(0.15));
    head->addWidget(new ElideLabel(title, kit::colors().ink, 1, QFont::DemiBold), 1);
    if (!note.isEmpty())
        head->addWidget(kit::label(note, kit::colors().muted, 0.75));
    texts->addLayout(head);
    texts->addWidget(kit::wrapped(detail, kit::colors().muted, 0.82));
    row->setSpacing(em(0.6));
    row->addLayout(texts, 1);
    row->addWidget(action, 0, Qt::AlignVCenter);
    card->body()->addLayout(row);
    return card;
}

void ToolsPage::refresh()
{
    const QVariantList tools = m_assistant->tools(), servers = m_assistant->servers();
    QStringList names;
    for (const QVariant &tool : tools)
        names << tool.toMap().value(QStringLiteral("name")).toString();
    if (names != m_shown) {
        m_shown = names;
        m_switches.clear();
        kit::clear(ui->toolsColumn);
        for (const QVariant &v : tools) {
            const QVariantMap tool = v.toMap();
            const QString name = tool.value(QStringLiteral("name")).toString();
            auto on = new Switch;
            on->setAccessibleName(name);
            connect(on, &Switch::toggled, m_assistant, [this, name](bool use) { m_assistant->setTool(name, use); });
            m_switches << on;
            ui->toolsColumn->addWidget(makeRow(name, tool.value(QStringLiteral("source")).toString(), tool.value(QStringLiteral("detail")).toString(), on));
        }
    }
    for (int i = 0; i < tools.size(); ++i) {
        const QSignalBlocker quiet(m_switches.at(i));
        m_switches.at(i)->setChecked(tools.at(i).toMap().value(QStringLiteral("on")).toBool());
        m_switches.at(i)->update();
    }
    kit::clear(ui->serversColumn);
    for (int i = 0; i < servers.size(); ++i) {
        const QVariantMap server = servers.at(i).toMap();
        const int count = server.value(QStringLiteral("tools")).toInt();
        auto remove = new QPushButton(tr("Remove"));
        connect(remove, &QPushButton::clicked, m_assistant, [this, i] { m_assistant->removeServer(i); });
        ui->serversColumn->addWidget(makeRow(server.value(QStringLiteral("name")).toString(), {},
                                             server.value(QStringLiteral("address")).toString() + (count == 1 ? tr(" · 1 tool") : tr(" · %1 tools").arg(count)), remove));
    }
    ui->servers->setVisible(!servers.isEmpty());
    const QString status = m_assistant->mcpStatus();
    ui->status->setText(status);
    ui->status->setVisible(!status.isEmpty());
    kit::setInk(ui->status, status.startsWith(QLatin1String("Connected")) ? QColor(0x34, 0xd3, 0x99) : kit::colors().muted);
}
