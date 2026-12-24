#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "kit.h"

#include <QKeyEvent>

using kit::em;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_assistant(new Assistant(this))
    , m_toast(new Toast(this, kit::colors().button))
{
    ui->setupUi(this);
    for (QLayout *l : {static_cast<QLayout *>(ui->outer), static_cast<QLayout *>(ui->row), static_cast<QLayout *>(ui->panelColumn)}) {
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(0);
    }
    for (const QString &tab : {tr("Model"), tr("Tools"), tr("Project")})
        ui->tabs->addTab(tab);
    kit::underline(ui->tabs);
    ui->tabs->setExpanding(true);
    ui->nav->addPage(QStringLiteral("💬"), tr("Chat"));
    ui->nav->addPage(QStringLiteral("🗂"), tr("Chats"));
    ui->nav->addPage(QStringLiteral("🧠"), tr("Model"));
    ui->nav->addPage(QStringLiteral("🛠"), tr("Tools"));
    ui->nav->addPage(QStringLiteral("📁"), tr("Project"));
    const NavPane::Look look{kit::colors().alternate, kit::colors().muted, QColor(0x38, 0xbd, 0xf8), QColor(0x38, 0xbd, 0xf8, 40), kit::colors().line};
    ui->nav->setLooks(look, look);
    ui->nav->setRail(false);
    kit::letShrink(this);

    ui->sessions->setAssistant(m_assistant);
    ui->chat->setAssistant(m_assistant);
    ui->model->setAssistant(m_assistant);
    ui->tools->setAssistant(m_assistant);
    ui->project->setAssistant(m_assistant);
    connect(ui->tabs, &QTabBar::currentChanged, ui->pages, &QStackedWidget::setCurrentIndex);
    connect(ui->nav, &NavPane::picked, this, &MainWindow::showPage);
    connect(ui->sessions, &SessionsPage::opened, this, [this] { showPage(Chat); });
    connect(ui->chat, &ChatPage::panelWanted, this, [this] {
        m_panelOpen = !m_panelOpen;
        arrange();
    });
    connect(ui->project, &ProjectPage::asked, this, [this](const QString &question) {
        if (!m_assistant->busy())
            m_assistant->send(question);
        showPage(Chat);
    });
    connect(m_assistant, &Assistant::toastChanged, this, [this] {
        if (!m_assistant->toast().isEmpty())
            m_toast->show(m_assistant->toast());
    });
    ui->sessions->setAttribute(Qt::WA_StyledBackground); // a plain widget paints none by itself
    arrange();
#ifdef Q_OS_ANDROID
    ui->centralwidget->setFocus();
#else
    ui->chat->setFocus();
#endif
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showPage(int page)
{
    m_page = page;
    if (page >= Model) {
        ui->tabs->setCurrentIndex(page - Model);
        m_panelOpen = true;
    }
    arrange();
}

void MainWindow::arrange()
{
    const bool phone = m_size == Phone, panel = m_size == Roomy || (m_size == Wide && m_panelOpen);
    ui->sessions->setVisible(phone ? m_page == Chats : m_size == Roomy || !m_panelOpen);
    ui->chat->setVisible(!phone || m_page == Chat);
    ui->panel->setVisible(phone ? m_page >= Model : panel);
    ui->tabs->setVisible(!phone);
    ui->nav->setVisible(phone);
    ui->nav->setCurrent(m_page);
    auto widen = [phone](QWidget *w, qreal wide) {
        w->setMinimumWidth(phone ? 0 : em(wide));
        w->setMaximumWidth(phone ? QWIDGETSIZE_MAX : em(wide));
    };
    widen(ui->sessions, 17);
    widen(ui->panel, 23);
    ui->chat->setCompact(phone);
    ui->chat->setPanelButton(m_size == Wide, m_panelOpen);
    m_toast->setBottom(em(phone ? 8 : 5));
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    const Size size = width() < em(44) ? Phone : width() < em(74) ? Wide : Roomy;
    if (size != m_size) {
        m_size = size;
        arrange();
    }
    QMainWindow::resizeEvent(event);
}

// Android's Back: to the chat, and from there Android puts the app away.
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Back && ((m_size == Phone && m_page != Chat) || (m_size == Wide && m_panelOpen))) {
        m_panelOpen = false;
        showPage(Chat);
        return;
    }
    QMainWindow::keyPressEvent(event);
}
