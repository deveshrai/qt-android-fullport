// The places, their forecasts and the settings, kept with QSettings, and the web services
// (none needs a key). Forecasts are kept, so the app opens with the last one.
#pragma once

#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>

#include <functional>

class QNetworkAccessManager;
class QTimer;

struct Place
{
    QString id, name, region, country; // country: its code
    double lat = 0, lon = 0;
};

struct Entry // what's known about a place
{
    QJsonObject forecast, air;
    qint64 fetched = 0; // ms
};

class Service : public QObject
{
    Q_OBJECT
public:
    explicit Service(QObject *parent = nullptr);

    QList<Place> places() const { return m_places; }
    int current() const { return m_current; }
    Place place() const { return m_places.value(m_current); }
    Entry entry(const QString &placeId) const { return m_entries.value(placeId); }
    Entry entry() const { return entry(place().id); }
    QString error() const { return m_error; }
    static QString age(qint64 since);

    void pick(int index);
    void add(const QJsonObject &found); // one of Open-Meteo's search results
    void remove(int index);
    void refresh();

    // The settings that aren't units (those are Wx's).
    int refreshMinutes() const { return m_refreshMinutes; }
    bool officialAlerts() const { return m_officialAlerts; }
    QString airports() const { return m_airports; }
    void setRefreshMinutes(int minutes);
    void setOfficialAlerts(bool on);
    void setAirports(const QString &ids);
    void setUnits(int temp, int wind, int pressure);

    // Gets JSON, or an error message; nothing once `context` is gone.
    void get(const QString &url, QObject *context, const std::function<void(const QJsonDocument &, const QString &)> &done);
    QNetworkAccessManager *network() const { return m_net; }

    static QString searchUrl(const QString &city);
    static QString archiveUrl(const Place &place, const QDate &from, const QDate &to);
    static QString alertsUrl(const Place &place);
    static QString metarUrl(const QString &ids);
    static QString tafUrl(const QString &ids);

signals:
    void changed();         // places, forecasts or units
    void placeChanged();    // another place is current
    void officialAlertsChanged();

private:
    void fetch(const Place &place);
    void save() const;
    QNetworkAccessManager *m_net;
    QTimer *m_timer;
    QList<Place> m_places;
    QHash<QString, Entry> m_entries;
    int m_current = 0, m_refreshMinutes = 15;
    bool m_officialAlerts = true;
    QString m_airports, m_error;
};
