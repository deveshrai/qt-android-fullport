#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "boardpage.h"
#include "boardspage.h"
#include "cardpanel.h"
#include "settingspage.h"
#include "store.h"
#include "workpage.h"

#include <QKeyEvent>
#include <QStackedWidget>

MainWindow::MainWindow(Store *store, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_boards(new QStackedWidget)
    , m_board(new BoardPage(store))
    , m_settings(new SettingsPage(store))
{
    ui->setupUi(this);
    kit::letShrink(this);
    const kit::Colors &c = kit::colors();
    QColor pill = c.accent;
    pill.setAlphaF(0.16f);
    Shell *shell = ui->centralwidget;
    shell->nav()->setLooks({QColor(0x1e, 0x1b, 0x4b), QColor(0xc7, 0xc9, 0xf5), Qt::white, QColor(255, 255, 255, 36), QColor(0x1e, 0x1b, 0x4b)},
                    {c.base, QColor(0x47, 0x55, 0x69), c.accent, pill, c.line});

    auto boards = new BoardsPage(store);
    auto work = new WorkPage(store);
    m_boards->addWidget(boards);
    m_boards->addWidget(m_board);
    shell->addPage(QStringLiteral("📋"), tr("Boards"), m_boards);
    shell->addPage(QStringLiteral("✅"), tr("My work"), work);
    shell->addPage(QStringLiteral("⚙️"), tr("Settings"), m_settings);
    m_panel = new CardPanel(store, shell);

    connect(boards, &BoardsPage::open, this, &MainWindow::openBoard);
    connect(m_board, &BoardPage::back, this, [this] { m_boards->setCurrentIndex(0); });
    connect(m_board, &BoardPage::openCard, this, [this](const QString &id) { m_panel->openCard(m_board->boardId(), id); });
    connect(work, &WorkPage::openCard, this, &MainWindow::openCard);
    connect(m_settings, &SettingsPage::toast, this, [this](const QString &text) { ui->centralwidget->toast()->show(text); });
    connect(shell->nav(), &NavPane::picked, this, [this](int page) {
        if (page == 0) // Boards again: all of them
            m_boards->setCurrentIndex(0);
    });
    connect(shell, &Shell::wideChanged, this, [this](bool wide) {
        m_board->setWide(wide);
        m_panel->setWide(wide);
    });
    m_board->setWide(true);
    shell->setBackHandler([this] { return goBack(); });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(int page) { ui->centralwidget->showPage(page); }

void MainWindow::openBoard(const QString &id)
{
    m_board->setBoard(id);
    m_settings->setBoard(id);
    m_boards->setCurrentIndex(1);
    showPage(0);
}

void MainWindow::openCard(const QString &boardId, const QString &cardId)
{
    openBoard(boardId);
    m_panel->openCard(boardId, cardId);
}

bool MainWindow::goBack()
{
    if (m_panel->isVisible()) {
        m_panel->close();
        return true;
    }
    if (ui->centralwidget->page() == 0 && m_boards->currentIndex() == 1) {
        m_boards->setCurrentIndex(0);
        return true;
    }
    return false;
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() != Qt::Key_Back || !ui->centralwidget->goBack()) // Android's
        QMainWindow::keyPressEvent(event);
}
