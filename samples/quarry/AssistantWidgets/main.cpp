// Assistant: a chat assistant that runs on this device, with llama.cpp. The Qt Widgets twin of
// the Qt Quick sample of the same name.
//   --ask "…"        a new chat with that question
//   --tab N          open on a page: 0 Chat, 1 Model, 2 Tools, 3 Project, 4 Chats
//   --project DIR    choose a project folder (and turn the project assistant on)
//   --mcp "ADDRESS"  connect to an MCP server
#include "mainwindow.h"

#include "kit.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QTimer>

static void setLook()
{
    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0b, 0x0e, 0x16);
    c.ink = QColor(0xe7, 0xe9, 0xf0);
    c.base = QColor(0x17, 0x1c, 0x2a);
    c.alternate = QColor(0x10, 0x14, 0x1f);
    c.button = QColor(0x1f, 0x25, 0x36);
    c.accent = QColor(0x7c, 0x6c, 0xf6);
    c.onAccent = Qt::white;
    c.muted = QColor(0x9a, 0xa3, 0xb8);
    c.line = QColor(0x26, 0x2d, 0x40);
    kit::setup(c, QStringLiteral(R"(
QPushButton { background: transparent; font-weight: 600; min-height: %1px; }
QPushButton[quiet="true"] { border: none; min-height: 0; }
QPushButton[primary="true"] { border: none; }
QPushButton#send { padding: 0; min-width: %9px; min-height: %9px; border-radius: %2px; } QPushButton#send:disabled { background: #3a3670; } QPushButton#send[stop="true"] { background: #ef4444; }
QLabel[section="true"] { color: #9aa3b8; font-weight: 600; font-size: %3px; }
QWidget#sessions, QFrame#panel { background: #10141f; }
QFrame#panel { border-left: 1px solid #262d40; }
QFrame#line { background: #262d40; }
QLabel#logo, QLabel#welcomeLogo { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #7c6cf6, stop:1 #38bdf8); border-radius: %2px; }
QFrame#composeBox { background: #10141f; border: 1px solid #262d40; border-radius: %4px; }
QFrame#composeBox QPlainTextEdit { background: transparent; border: none; }
QFrame#statusBox { background: #171c2a; border-radius: %5px; }
QFrame#projectMark { background: #10241b; border-radius: %6px; }
QProgressBar { background: #1f2536; border: none; border-radius: %7px; max-height: %8px; } QProgressBar::chunk { background: #38bdf8; border-radius: %7px; }
QListView { background: transparent; border: none; }
)").arg(kit::em(1.25)).arg(kit::em(0.7)).arg(kit::em(0.75)).arg(kit::em(0.9)).arg(kit::em(0.6)).arg(kit::em(0.8)).arg(kit::em(0.2)).arg(kit::em(0.4)).arg(kit::em(2.6)));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Assistant Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    args.addOptions({{QStringLiteral("ask"), QStringLiteral("Start a chat with this question"), QStringLiteral("text")},
                     {QStringLiteral("tab"), QStringLiteral("Open on a page"), QStringLiteral("n")},
                     {QStringLiteral("project"), QStringLiteral("A project folder"), QStringLiteral("dir")},
                     {QStringLiteral("mcp"), QStringLiteral("An MCP server to connect to"), QStringLiteral("address")}});
    args.process(a);

    MainWindow w;
    Assistant *assistant = w.assistant();
    w.show();
    if (args.isSet(QStringLiteral("project")))
        assistant->chooseProject(QUrl::fromLocalFile(args.value(QStringLiteral("project"))));
    if (args.isSet(QStringLiteral("mcp")))
        assistant->addServer(args.value(QStringLiteral("mcp")));
    if (args.isSet(QStringLiteral("tab"))) {
        static const int pages[] = {MainWindow::Chat, MainWindow::Model, MainWindow::Tools, MainWindow::Project, MainWindow::Chats};
        w.showPage(pages[qBound(0, args.value(QStringLiteral("tab")).toInt(), 4)]);
    }
    if (args.isSet(QStringLiteral("ask"))) {
        assistant->newChat();
        // After any MCP server has had a moment to connect.
        QTimer::singleShot(args.isSet(QStringLiteral("mcp")) ? 3000 : 300, assistant,
                           [assistant, question = args.value(QStringLiteral("ask"))] { assistant->send(question); });
    }
    return QApplication::exec();
}
