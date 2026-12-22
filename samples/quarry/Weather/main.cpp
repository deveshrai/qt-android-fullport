// Weather: the weather for your places, in a dark design whose sky follows the weather.
// A Qt Quick port of the PeroxIDE sample "Weather".   appWeather [--page radar]
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QNetworkRequest>
#include <QQmlApplicationEngine>
#include <QQmlNetworkAccessManagerFactory>
#include <QQuickStyle>
#include <QStandardPaths>

// Every request (XMLHttpRequest, map and radar tiles) says which app it is: OpenStreetMap's
// tile servers refuse anonymous clients. Answers are cached on disk.
class NetworkFactory : public QQmlNetworkAccessManagerFactory
{
public:
    QNetworkAccessManager *create(QObject *parent) override
    {
        auto nam = new Manager(parent);
        auto cache = new QNetworkDiskCache(nam);
        cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/http"));
        cache->setMaximumCacheSize(50 * 1024 * 1024);
        nam->setCache(cache);
        return nam;
    }

private:
    class Manager : public QNetworkAccessManager
    {
    public:
        using QNetworkAccessManager::QNetworkAccessManager;

    protected:
        QNetworkReply *createRequest(Operation op, const QNetworkRequest &original, QIODevice *data) override
        {
            QNetworkRequest request(original);
            request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("QtWeatherSample/1.0 (Qt %1)").arg(QString::fromLatin1(qVersion())));
            return QNetworkAccessManager::createRequest(op, request, data);
        }
    };
};

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Weather"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page: overview, alerts, radar, airports, history, settings."), QStringLiteral("page")});
    args.process(app);

    QQmlApplicationEngine engine;
    NetworkFactory factory;
    engine.setNetworkAccessManagerFactory(&factory);
    engine.setInitialProperties({{QStringLiteral("startPage"), args.value(QStringLiteral("page"))}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Weather", "Main");
    return app.exec();
}
