// Team Kanban: boards of columns and cards for a team, kept as files in a folder you can
// share; no server. A Qt Quick port of the PeroxIDE sample of the same name.
//   appTeamKanban [--page boards|work|settings] [--board "Website relaunch"]
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Team Kanban"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page: boards, work, settings."), QStringLiteral("page")});
    args.addOption({QStringLiteral("board"), QStringLiteral("Open a board by its name."), QStringLiteral("name")});
    args.process(app);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("startPage"), args.value(QStringLiteral("page"))},
                                 {QStringLiteral("startBoard"), args.value(QStringLiteral("board"))}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("TeamKanban", "Main");
    return app.exec();
}
