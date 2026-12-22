// Stock Dashboard: the Stock Viewer again, dark, with a watchlist of live prices, a filled
// chart and stat tiles. A Qt Quick port of the PeroxIDE sample.   appStockDashboard [TICKER]
#include "stockdata.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Stock Dashboard"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    qmlRegisterType<StockData>("Stocks", 1, 0, "StockData");

    QQmlApplicationEngine engine;
    const QStringList args = QGuiApplication::arguments();
    engine.setInitialProperties({{QStringLiteral("startTicker"), args.size() > 1 ? args.at(1) : QStringLiteral("AAPL")}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("StockDashboard", "Main");
    return app.exec();
}
