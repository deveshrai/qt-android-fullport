// Weather words, icons, colors and units; the summary sentence and the warnings worked out
// from the forecast (Open-Meteo's JSON).
#pragma once

#include <QColor>
#include <QCoreApplication>
#include <QDate>
#include <QJsonObject>
#include <QList>
#include <QString>

class Wx
{
    Q_DECLARE_TR_FUNCTIONS(Wx)
public:
    // The units: indexes into the choices in Settings.
    static inline int tempUnit = 0;     // °C, °F
    static inline int windUnit = 0;     // km/h, mph, m/s, kn
    static inline int pressureUnit = 0; // hPa, inHg

    static QString temp(double celsius);
    static QString wind(double kmh);
    static QString pressure(double hpa);

    enum Kind { Sun, Moon, FewClouds, FewCloudsNight, Clouds, Fog, Drizzle, Rain, Snow, Storm, Ice };
    struct Sky
    {
        Kind kind = Clouds;
        QString words;
    };
    static Sky describe(int code, bool day); // a WMO weather code
    static QString icon(Kind kind);
    static std::pair<QColor, QColor> colors(Kind kind); // the sky behind the overview, top and bottom
    static QString compass(double degrees);
    static QString uvLevel(double uv);
    static QString airLevel(double aqi);

    static QDate today(const QJsonObject &forecast); // there, not here
    static QString dayName(const QDate &day, const QDate &today);
    static QString summary(const QJsonObject &forecast);
    static QString pressureTrend(const QJsonObject &forecast);

    struct Warning
    {
        QString title, detail;
        bool severe;
    };
    static QList<Warning> warnings(const QJsonObject &forecast);

    struct Hour
    {
        QString time;
        double temp;
        int chance;
        Kind kind;
    };
    static QList<Hour> next24(const QJsonObject &forecast);

private:
    static QString wet(int code);
    static int hourNow(const QJsonObject &forecast); // its index in the hourly lists
};
