// Team Kanban: boards of columns and cards for a team, kept as files in a folder you can
// share; no server. The Qt Widgets twin of the Qt Quick sample of the same name.
//   TeamKanbanWidgets [--page work|settings] [--board "Website relaunch"] [--card "Checkout API"]
#include "mainwindow.h"

#include "kit.h"
#include "store.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

static void setLook()
{
    kit::Colors c;
    c.window = QColor(0xf4, 0xf5, 0xf7);
    c.ink = QColor(0x1f, 0x23, 0x28);
    c.base = Qt::white;
    c.alternate = QColor(0xf9, 0xfa, 0xfb);
    c.button = QColor(0xe5, 0xe7, 0xeb);
    c.accent = QColor(0x4f, 0x46, 0xe5);
    c.onAccent = Qt::white;
    c.muted = QColor(0x6b, 0x72, 0x80);
    c.line = QColor(0xd5, 0xd9, 0xde);
    kit::setup(c);
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Team Kanban Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page: work, settings."), QStringLiteral("page")});
    args.addOption({QStringLiteral("board"), QStringLiteral("Open a board by its name."), QStringLiteral("name")});
    args.addOption({QStringLiteral("card"), QStringLiteral("Open a card of that board by its title."), QStringLiteral("title")});
    args.process(a);

    Store store;
    MainWindow w(&store);
    const QString page = args.value(QStringLiteral("page")), wanted = args.value(QStringLiteral("board")), title = args.value(QStringLiteral("card"));
    if (page == u"work" || page == u"settings")
        w.showPage(page == u"work" ? 1 : 2);
    for (const QVariant &b : store.boards()) {
        const QString id = b.toMap().value(QStringLiteral("id")).toString();
        if (wanted.isEmpty() || b.toMap().value(QStringLiteral("name")).toString() != wanted)
            continue;
        w.openBoard(id);
        for (const QVariant &column : store.board(id).value(QStringLiteral("columns")).toList())
            for (const QVariant &card : column.toMap().value(QStringLiteral("cards")).toList())
                if (!title.isEmpty() && card.toMap().value(QStringLiteral("title")).toString() == title)
                    w.openCard(id, card.toMap().value(QStringLiteral("id")).toString());
    }
    w.show();
    return QApplication::exec();
}
