#include "window.h"

#include "boardpage.h"
#include "boardspage.h"
#include "cardpanel.h"
#include "settingspage.h"
#include "store.h"
#include "workpage.h"

#include <QStackedWidget>

Window::Window(Store *store, QWidget *parent)
    : Shell(40, parent), m_boards(new QStackedWidget), m_board(new BoardPage(store)), m_settings(new SettingsPage(store))
{
    setWindowTitle(tr("Team Kanban"));
    resize(1200, 780);
    const kit::Colors &c = kit::colors();
    QColor pill = c.accent;
    pill.setAlphaF(0.16f);
    nav()->setLooks({QColor(0x1e, 0x1b, 0x4b), QColor(0xc7, 0xc9, 0xf5), Qt::white, QColor(255, 255, 255, 36), QColor(0x1e, 0x1b, 0x4b)},
                    {c.base, QColor(0x47, 0x55, 0x69), c.accent, pill, c.line});

    auto boards = new BoardsPage(store);
    auto work = new WorkPage(store);
    m_boards->addWidget(boards);
    m_boards->addWidget(m_board);
    addPage(QStringLiteral("📋"), tr("Boards"), m_boards);
    addPage(QStringLiteral("✅"), tr("My work"), work);
    addPage(QStringLiteral("⚙️"), tr("Settings"), m_settings);
    m_panel = new CardPanel(store, this);

    connect(boards, &BoardsPage::open, this, &Window::openBoard);
    connect(m_board, &BoardPage::back, this, [this] { m_boards->setCurrentIndex(0); });
    connect(m_board, &BoardPage::openCard, this, [this](const QString &id) { m_panel->openCard(m_board->boardId(), id); });
    connect(work, &WorkPage::openCard, this, &Window::openCard);
    connect(m_settings, &SettingsPage::toast, this, [this](const QString &text) { toast()->show(text); });
    connect(nav(), &NavPane::picked, this, [this](int page) {
        if (page == 0) // Boards again: all of them
            m_boards->setCurrentIndex(0);
    });
    connect(this, &Shell::wideChanged, this, [this](bool wide) {
        m_board->setWide(wide);
        m_panel->setWide(wide);
    });
    m_board->setWide(true);
}

void Window::openBoard(const QString &id)
{
    m_board->setBoard(id);
    m_settings->setBoard(id);
    m_boards->setCurrentIndex(1);
    showPage(0);
}

void Window::openCard(const QString &boardId, const QString &cardId)
{
    openBoard(boardId);
    m_panel->openCard(boardId, cardId);
}

bool Window::goBack()
{
    if (m_panel->isVisible()) {
        m_panel->close();
        return true;
    }
    if (page() == 0 && m_boards->currentIndex() == 1) {
        m_boards->setCurrentIndex(0);
        return true;
    }
    return Shell::goBack();
}
