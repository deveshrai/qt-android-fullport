#include "service.h"

#include "wx.h"

#include <QDateTime>
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QPointer>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <algorithm>

// Every request says which app it is: OpenStreetMap's tile servers refuse anonymous clients.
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

static QJsonObject toJson(const Place &p)
{
    return {{QStringLiteral("id"), p.id}, {QStringLiteral("name"), p.name}, {QStringLiteral("region"), p.region},
            {QStringLiteral("cc"), p.country}, {QStringLiteral("lat"), p.lat}, {QStringLiteral("lon"), p.lon}};
}

static Place toPlace(const QJsonObject &o)
{
    return {o[QLatin1String("id")].toVariant().toString(), o[QLatin1String("name")].toString(), o[QLatin1String("region")].toString(),
            o[QLatin1String("cc")].toString(), o[QLatin1String("lat")].toDouble(), o[QLatin1String("lon")].toDouble()};
}

Service::Service(QObject *parent)
    : QObject(parent), m_net(new Manager(this)), m_timer(new QTimer(this))
{
    auto cache = new QNetworkDiskCache(m_net);
    cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/http"));
    cache->setMaximumCacheSize(50 * 1024 * 1024);
    m_net->setCache(cache);

    QSettings s;
    Wx::tempUnit = qBound(0, s.value(QStringLiteral("tempUnit")).toInt(), 1);
    Wx::windUnit = qBound(0, s.value(QStringLiteral("windUnit")).toInt(), 3);
    Wx::pressureUnit = qBound(0, s.value(QStringLiteral("pressureUnit")).toInt(), 1);
    m_refreshMinutes = qMax(10, s.value(QStringLiteral("refreshMinutes"), 15).toInt());
    m_officialAlerts = s.value(QStringLiteral("officialAlerts"), true).toBool();
    m_airports = s.value(QStringLiteral("airports"), QStringLiteral("KJFK EGLL LPPT")).toString();
    for (const QJsonValue &p : QJsonDocument::fromJson(s.value(QStringLiteral("places")).toByteArray()).array())
        m_places << toPlace(p.toObject());
    if (m_places.isEmpty())
        m_places = {{QStringLiteral("lisbon"), tr("Lisbon"), tr("Lisbon, Portugal"), QStringLiteral("PT"), 38.7223, -9.1393},
                    {QStringLiteral("nyc"), tr("New York"), tr("New York, United States"), QStringLiteral("US"), 40.7128, -74.0060},
                    {QStringLiteral("tokyo"), tr("Tokyo"), tr("Tokyo, Japan"), QStringLiteral("JP"), 35.6895, 139.6917}};
    const QJsonObject saved = QJsonDocument::fromJson(s.value(QStringLiteral("cache")).toByteArray()).object();
    for (auto it = saved.begin(); it != saved.end(); ++it)
        m_entries[it.key()] = {it.value()[QLatin1String("fc")].toObject(), it.value()[QLatin1String("air")].toObject(), it.value()[QLatin1String("fetched")].toInteger()};

    connect(m_timer, &QTimer::timeout, this, &Service::refresh);
    m_timer->start(m_refreshMinutes * 60000);
    refresh();
}

void Service::save() const
{
    QJsonArray places;
    QJsonObject cache;
    for (const Place &p : m_places) {
        places.append(toJson(p));
        const Entry e = m_entries.value(p.id);
        if (e.fetched)
            cache[p.id] = QJsonObject{{QStringLiteral("fc"), e.forecast}, {QStringLiteral("air"), e.air}, {QStringLiteral("fetched"), e.fetched}};
    }
    QSettings s;
    s.setValue(QStringLiteral("places"), QJsonDocument(places).toJson(QJsonDocument::Compact));
    s.setValue(QStringLiteral("cache"), QJsonDocument(cache).toJson(QJsonDocument::Compact));
}

void Service::get(const QString &url, QObject *context, const std::function<void(const QJsonDocument &, const QString &)> &done)
{
    QNetworkRequest request{QUrl(url)};
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(30000);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, done, context = QPointer<QObject>(context)] {
        reply->deleteLater();
        if (!context)
            return;
        const QString host = reply->url().host();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError) {
            done({}, status ? tr("HTTP %1 from %2").arg(status).arg(host) : tr("No connection to %1").arg(host));
            return;
        }
        const QByteArray body = reply->readAll();
        QJsonDocument json = QJsonDocument::fromJson(body);
        if (json.isNull() && body.isEmpty()) // aviationweather.gov: nothing for those airports
            json = QJsonDocument(QJsonArray());
        done(json, json.isNull() ? tr("Unreadable answer from %1").arg(host) : QString());
    });
}

void Service::refresh()
{
    for (const Place &p : std::as_const(m_places))
        fetch(p);
}

void Service::fetch(const Place &p)
{
    const QString at = QStringLiteral("latitude=%1&longitude=%2").arg(p.lat, 0, 'f', 4).arg(p.lon, 0, 'f', 4);
    get(QStringLiteral("https://api.open-meteo.com/v1/forecast?") + at
            + QStringLiteral("&current=temperature_2m,apparent_temperature,relative_humidity_2m,dew_point_2m,is_day,weather_code,wind_speed_10m,wind_direction_10m,"
                             "wind_gusts_10m,pressure_msl,precipitation,visibility,uv_index"
                             "&hourly=temperature_2m,precipitation_probability,weather_code,is_day,pressure_msl"
                             "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,precipitation_sum,sunrise,sunset,"
                             "uv_index_max,wind_speed_10m_max,wind_gusts_10m_max&timezone=auto&forecast_days=8"),
        this, [this, id = p.id](const QJsonDocument &json, const QString &error) {
            m_error = error;
            if (error.isEmpty()) {
                m_entries[id].forecast = json.object();
                m_entries[id].fetched = QDateTime::currentMSecsSinceEpoch();
                save();
            }
            emit changed();
        });
    get(QStringLiteral("https://air-quality-api.open-meteo.com/v1/air-quality?") + at + QStringLiteral("&current=us_aqi,pm2_5"), this,
        [this, id = p.id](const QJsonDocument &json, const QString &error) {
            if (!error.isEmpty())
                return;
            m_entries[id].air = json.object();
            emit changed();
        });
}

QString Service::age(qint64 since)
{
    const int minutes = qRound((QDateTime::currentMSecsSinceEpoch() - since) / 60000.0);
    return minutes < 1 ? tr("just now") : minutes < 60 ? tr("%1 min ago").arg(minutes) : tr("%1 h ago").arg(qRound(minutes / 60.0));
}

void Service::pick(int index)
{
    if (index < 0 || index >= m_places.size())
        return;
    m_current = index;
    emit changed();
    emit placeChanged();
}

void Service::add(const QJsonObject &r)
{
    QStringList region{r[QLatin1String("admin1")].toString(), r[QLatin1String("country")].toString()};
    region.removeAll(QString());
    const Place p{r[QLatin1String("id")].toVariant().toString(), r[QLatin1String("name")].toString(), region.join(QStringLiteral(", ")),
                  r[QLatin1String("country_code")].toString(), r[QLatin1String("latitude")].toDouble(), r[QLatin1String("longitude")].toDouble()};
    auto known = std::find_if(m_places.begin(), m_places.end(), [&p](const Place &x) { return x.id == p.id; });
    const int index = int(known - m_places.begin());
    if (known == m_places.end()) {
        m_places << p;
        save();
        fetch(p);
    }
    pick(index);
}

void Service::remove(int index)
{
    m_entries.remove(m_places.at(index).id);
    m_places.removeAt(index);
    if (index < m_current || m_current >= m_places.size())
        m_current = qMax(0, m_current - 1);
    save();
    emit changed();
    emit placeChanged();
}

void Service::setUnits(int temp, int wind, int pressure)
{
    Wx::tempUnit = temp;
    Wx::windUnit = wind;
    Wx::pressureUnit = pressure;
    QSettings s;
    s.setValue(QStringLiteral("tempUnit"), temp);
    s.setValue(QStringLiteral("windUnit"), wind);
    s.setValue(QStringLiteral("pressureUnit"), pressure);
    emit changed();
}

void Service::setRefreshMinutes(int minutes)
{
    m_refreshMinutes = minutes;
    QSettings().setValue(QStringLiteral("refreshMinutes"), minutes);
    m_timer->start(minutes * 60000);
}

void Service::setOfficialAlerts(bool on)
{
    m_officialAlerts = on;
    QSettings().setValue(QStringLiteral("officialAlerts"), on);
    emit officialAlertsChanged();
}

void Service::setAirports(const QString &ids)
{
    m_airports = ids;
    QSettings().setValue(QStringLiteral("airports"), ids);
}

static QString encoded(const QString &text) { return QString::fromLatin1(QUrl::toPercentEncoding(text)); }

QString Service::searchUrl(const QString &city) { return QStringLiteral("https://geocoding-api.open-meteo.com/v1/search?name=%1&count=8&language=en&format=json").arg(encoded(city)); }
QString Service::metarUrl(const QString &ids) { return QStringLiteral("https://aviationweather.gov/api/data/metar?ids=%1&format=json").arg(ids); }
QString Service::tafUrl(const QString &ids) { return QStringLiteral("https://aviationweather.gov/api/data/taf?ids=%1&format=json").arg(ids); }

QString Service::alertsUrl(const Place &p)
{
    return QStringLiteral("https://api.weather.gov/alerts/active?point=%1,%2").arg(p.lat, 0, 'f', 4).arg(p.lon, 0, 'f', 4);
}

QString Service::archiveUrl(const Place &p, const QDate &from, const QDate &to)
{
    return QStringLiteral("https://archive-api.open-meteo.com/v1/archive?latitude=%1&longitude=%2&start_date=%3&end_date=%4&daily=temperature_2m_max,temperature_2m_min&timezone=auto")
        .arg(p.lat, 0, 'f', 4).arg(p.lon, 0, 'f', 4).arg(from.toString(Qt::ISODate), to.toString(Qt::ISODate));
}
