// Assistant: a chat assistant that runs on this device, with llama.cpp. A Qt Quick port of
// PeroxIDE's ai-assistant sample.
//   --ask "…"        a new chat with that question
//   --tab N          open on a page: 0 Chat, 1 Model, 2 Tools, 3 Project
//   --project DIR    choose a project folder (and turn the project assistant on)
//   --mcp "ADDRESS"  connect to an MCP server
#include "assistant.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTimer>
#include <QUrl>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Assistant"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    // A dark app: on Android this also makes the status bar's icons light.
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    QCommandLineParser args;
    args.addHelpOption();
    args.addOptions({{QStringLiteral("ask"), QStringLiteral("Start a chat with this question"), QStringLiteral("text")},
                     {QStringLiteral("tab"), QStringLiteral("Open on a page"), QStringLiteral("n")},
                     {QStringLiteral("project"), QStringLiteral("A project folder"), QStringLiteral("dir")},
                     {QStringLiteral("mcp"), QStringLiteral("An MCP server to connect to"), QStringLiteral("address")}});
    args.process(app);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Assistant", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    auto *assistant = engine.singletonInstance<Assistant *>("Assistant", "Assistant");
    QObject *window = engine.rootObjects().constFirst();
    if (args.isSet(QStringLiteral("project")))
        assistant->chooseProject(QUrl::fromLocalFile(args.value(QStringLiteral("project"))));
    if (args.isSet(QStringLiteral("mcp")))
        assistant->addServer(args.value(QStringLiteral("mcp")));
    if (args.isSet(QStringLiteral("tab"))) {
        // A phone's page (Chat, Chats, Model, Tools, Project) and the panel's tab alike.
        const int t = std::clamp(args.value(QStringLiteral("tab")).toInt(), 0, 3);
        window->setProperty("page", t == 0 ? 0 : t + 1);
        if (QObject *panel = window->findChild<QObject *>(QStringLiteral("panel")))
            panel->setProperty("tab", std::max(0, t - 1));
    }
    if (args.isSet(QStringLiteral("ask"))) {
        assistant->newChat();
        // After any MCP server has had a moment to connect.
        QTimer::singleShot(args.isSet(QStringLiteral("mcp")) ? 3000 : 300, assistant,
                           [assistant, q = args.value(QStringLiteral("ask"))] { assistant->send(q); });
    }
    return app.exec();
}
