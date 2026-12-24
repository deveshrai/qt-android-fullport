#include "chatpage.h"
#include "ui_chatpage.h"

#include "assistant.h"
#include "kit.h"
#include "messageview.h"

#include <QFileDialog>
#include <QScrollBar>
#include <QStyle>

using kit::em;

ChatPage::ChatPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ChatPage)
{
    ui->setupUi(this);
    ui->column->setContentsMargins(0, 0, 0, 0);
    ui->column->setSpacing(0);
    ui->head->setSpacing(em(0.6));
    ui->head->setStretch(0, 1);
    ui->title->setFont(kit::font(1.1, QFont::DemiBold));
    ui->agentsLabel->setFont(kit::font(0.85));
    kit::setInk(ui->agentsLabel, kit::colors().muted);
    ui->projectRow->setContentsMargins(em(0.6), em(0.3), em(0.7), em(0.3));
    ui->projectIcon->setPixmap(QIcon(QStringLiteral(":/icons/folder-code.svg")).pixmap(QSize(em(), em()), devicePixelRatioF()));
    ui->projectText->setFont(kit::font(0.85, QFont::DemiBold));
    kit::setInk(ui->projectText, QColor(0x34, 0xd3, 0x99));
    ui->line->setFrameShape(QFrame::NoFrame);
    ui->line->setFixedHeight(1);
    ui->welcomeColumn->setSpacing(em(0.6));
    ui->welcomeLogo->setFixedSize(em(3.6), em(3.6));
    ui->welcomeLogo->setPixmap(QIcon(QStringLiteral(":/icons/sparkles.svg")).pixmap(QSize(em(1.8), em(1.8)), devicePixelRatioF()));
    ui->welcomeTitle->setFont(kit::font(1.2, QFont::DemiBold));
    kit::setInk(ui->welcomeText, kit::colors().muted);
    kit::setInk(ui->welcomeWarning, QColor(0xf5, 0x9e, 0x0b));
    ui->messagesColumn->setSpacing(em(0.2));
    ui->messagesColumn->addStretch();
    ui->composeRow->setContentsMargins(em(0.6), em(0.6), em(0.6), em(0.6));
    ui->composeRow->setAlignment(ui->send, Qt::AlignBottom);
    ui->send->setIconSize({em(1.2), em(1.2)});
    ui->body->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    ui->body->setMinimumHeight(1); // it gives way to a screen keyboard, not the composer
    kit::fingerScroll(ui->messages);
#ifndef Q_OS_ANDROID // there the keyboard would cover half the page
    setFocusProxy(ui->input);
#endif
    connect(ui->panelButton, &QPushButton::clicked, this, &ChatPage::panelWanted);
    connect(ui->input, &Composer::sent, this, &ChatPage::send);
    connect(ui->input, &QPlainTextEdit::textChanged, this, &ChatPage::refresh);
    QScrollBar *bar = ui->messages->verticalScrollBar();
    connect(bar, &QScrollBar::valueChanged, this, [this, bar](int value) { m_following = value >= bar->maximum() - em(1); });
    connect(bar, &QScrollBar::rangeChanged, this, [this, bar](int, int maximum) {
        if (m_following)
            bar->setValue(maximum);
    });
}

ChatPage::~ChatPage()
{
    delete ui;
}

void ChatPage::setAssistant(Assistant *assistant)
{
    m_assistant = assistant;
    connect(ui->agents, &Switch::toggled, assistant, &Assistant::setAgents);
    connect(ui->send, &QPushButton::clicked, this, [this] {
        if (m_assistant->busy())
            m_assistant->stop();
        else
            send();
    });
    for (auto changed : {&Assistant::sessionsChanged, &Assistant::busyChanged, &Assistant::statusChanged, &Assistant::settingsChanged, &Assistant::projectChanged})
        connect(assistant, changed, this, &ChatPage::refresh);
    MessageList *list = assistant->messages();
    connect(list, &QAbstractItemModel::modelReset, this, &ChatPage::rebuild);
    connect(list, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &, int first, int last) {
        m_following = true;
        for (int row = first; row <= last; ++row)
            showMessage(row);
        refresh();
    });
    connect(list, &QAbstractItemModel::dataChanged, this, [this](const QModelIndex &first, const QModelIndex &last) {
        for (int row = first.row(); row <= last.row(); ++row)
            showMessage(row);
    });
    rebuild();
}

void ChatPage::showMessage(int row)
{
    if (row == m_messages.size()) {
        auto message = new MessageView;
        connect(message, &MessageView::copied, m_assistant, &Assistant::copy);
        connect(message, &MessageView::saved, this, &ChatPage::saveCode);
        ui->messagesColumn->insertWidget(row, message);
        m_messages << message;
    }
    const QModelIndex index = m_assistant->messages()->index(row);
    m_messages.at(row)->setMessage(index.data(MessageList::MineRole).toBool(), index.data(MessageList::WhoRole).toString(), index.data(MessageList::MetaRole).toString(),
                                   index.data(MessageList::BlocksRole).toList(), index.data(MessageList::StreamingRole).toBool());
}

void ChatPage::rebuild()
{
    for (MessageView *message : std::as_const(m_messages)) {
        message->hide();
        message->deleteLater();
    }
    m_messages.clear();
    m_following = true;
    for (int row = 0; row < m_assistant->messages()->rowCount(); ++row)
        showMessage(row);
    refresh();
}

void ChatPage::refresh()
{
    const bool busy = m_assistant->busy();
    ui->title->setText(m_assistant->chatTitle());
    ui->projectMark->setVisible(m_assistant->projectMode() && !m_compact);
    ui->agentsLabel->setText(m_compact ? tr("Plan") : tr("Plan, do, review"));
    ui->agents->setChecked(m_assistant->agents());
    ui->body->setCurrentWidget(m_messages.isEmpty() ? ui->welcome : static_cast<QWidget *>(ui->messages));
    ui->welcomeWarning->setVisible(!m_assistant->ready());
    ui->send->setIcon(QIcon(busy ? QStringLiteral(":/icons/square.svg") : QStringLiteral(":/icons/arrow-up.svg")));
    ui->send->setAccessibleName(busy ? tr("Stop") : tr("Send"));
    ui->send->setEnabled(busy || !ui->input->toPlainText().trimmed().isEmpty());
    if (ui->send->property("stop").toBool() != busy) {
        ui->send->setProperty("stop", busy); // red: see main.cpp's style sheet
        ui->send->style()->polish(ui->send);
    }
}

void ChatPage::send()
{
    if (m_assistant->busy() || ui->input->toPlainText().trimmed().isEmpty())
        return;
    const QString text = ui->input->toPlainText();
    ui->input->clear();
    m_assistant->send(text);
}

void ChatPage::saveCode(const QString &code, const QString &language)
{
    const QUrl file = QFileDialog::getSaveFileUrl(window(), tr("Save the code"), QUrl(m_assistant->codeFileName(language)));
    if (!file.isEmpty())
        m_assistant->saveCode(code, file);
}

void ChatPage::setCompact(bool compact)
{
    m_compact = compact;
    ui->head->setContentsMargins(em(compact ? 1 : 1.6), em(0.6), em(compact ? 0.6 : 1.2), em(0.6));
    ui->messagesColumn->setContentsMargins(em(compact ? 0.8 : 1.6), em(0.4), em(compact ? 0.8 : 1.6), em(0.4));
    const int side = em(compact ? 0.6 : 1.2);
    ui->composeOuter->setContentsMargins(side, 0, side, side);
    if (m_assistant)
        refresh();
}

void ChatPage::setPanelButton(bool shown, bool on)
{
    ui->panelButton->setVisible(shown);
    ui->panelButton->setText(on ? tr("Close") : tr("Model && tools"));
}

void ChatPage::resizeEvent(QResizeEvent *event)
{
    const int side = qMax(em(1), (width() - em(28)) / 2);
    ui->welcomeColumn->setContentsMargins(side, 0, side, 0);
    QWidget::resizeEvent(event);
}
