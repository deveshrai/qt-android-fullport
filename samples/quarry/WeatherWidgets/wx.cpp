#include "wx.h"

#include <QDateTime>
#include <QJsonArray>
#include <QLocale>

// daily.temperature_2m_max[2] and the like
static double daily(const QJsonObject &fc, const char *key, int day) { return fc[QLatin1String("daily")][QLatin1String(key)][day].toDouble(); }
static int days(const QJsonObject &fc) { return qMin(7, int(fc[QLatin1String("daily")][QLatin1String("time")].toArray().size())); }
static QDate date(const QJsonObject &fc, int day) { return QDate::fromString(fc[QLatin1String("daily")][QLatin1String("time")][day].toString(), Qt::ISODate); }
static QString weekday(const QDate &day) { return QLocale().toString(day, QStringLiteral("dddd")); }

QString Wx::temp(double c) { return QStringLiteral("%1°").arg(qRound(tempUnit == 1 ? c * 9 / 5 + 32 : c)); }

QString Wx::wind(double kmh)
{
    static const double factors[] = {1, 0.621371, 1 / 3.6, 0.539957};
    static const char *const names[] = {"km/h", "mph", "m/s", "kn"};
    return QStringLiteral("%1 %2").arg(qRound(kmh * factors[windUnit])).arg(QLatin1String(names[windUnit]));
}

QString Wx::pressure(double hpa)
{
    return pressureUnit == 1 ? QStringLiteral("%1 inHg").arg(hpa * 0.02953, 0, 'f', 2) : QStringLiteral("%1 hPa").arg(qRound(hpa));
}

Wx::Sky Wx::describe(int c, bool day)
{
    if (c <= 1) return {day ? Sun : Moon, c == 0 ? tr("Clear") : tr("Mostly clear")};
    if (c == 2) return {day ? FewClouds : FewCloudsNight, tr("Partly cloudy")};
    if (c == 45 || c == 48) return {Fog, tr("Fog")};
    if (c >= 51 && c <= 55) return {Drizzle, tr("Drizzle")};
    if (c == 56 || c == 57) return {Ice, tr("Freezing drizzle")};
    if (c == 61) return {Rain, tr("Light rain")};
    if (c == 63) return {Rain, tr("Rain")};
    if (c == 65) return {Rain, tr("Heavy rain")};
    if (c == 66 || c == 67) return {Ice, tr("Freezing rain")};
    if (c == 71) return {Snow, tr("Light snow")};
    if (c == 73) return {Snow, tr("Snow")};
    if (c == 75) return {Snow, tr("Heavy snow")};
    if (c == 77) return {Snow, tr("Snow grains")};
    if (c == 80) return {Rain, tr("Showers")};
    if (c == 81) return {Rain, tr("Rain showers")};
    if (c == 82) return {Rain, tr("Violent showers")};
    if (c == 85 || c == 86) return {Snow, tr("Snow showers")};
    if (c == 95) return {Storm, tr("Thunderstorms")};
    if (c == 96 || c == 99) return {Storm, tr("Thunderstorms with hail")};
    return {Clouds, tr("Cloudy")};
}

QString Wx::icon(Kind kind)
{
    static const char *const icons[] = {"☀️", "🌙", "⛅", "☁️", "☁️", "🌫️", "🌦️", "🌧️", "❄️", "⛈️", "🧊"};
    return QString::fromUtf8(icons[kind]);
}

std::pair<QColor, QColor> Wx::colors(Kind kind)
{
    switch (kind) {
    case Sun: return {0x1d4ed8, 0x0c4a6e};
    case Moon: return {0x111c44, 0x020617};
    case FewClouds: return {0x1e40af, 0x334155};
    case FewCloudsNight: return {0x1e2a4a, 0x0b1220};
    case Fog: return {0x475569, 0x1e293b};
    case Drizzle:
    case Rain: return {0x1e3a5f, 0x0f172a};
    case Snow:
    case Ice: return {0x475569, 0x1e3a8a};
    case Storm: return {0x312e81, 0x0f172a};
    case Clouds: break;
    }
    return {0x334155, 0x111827};
}

QString Wx::compass(double degrees)
{
    static const char *const names[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    return QLatin1String(names[((qRound(degrees / 45) % 8) + 8) % 8]);
}

QString Wx::uvLevel(double uv) { return uv < 3 ? tr("Low") : uv < 6 ? tr("Moderate") : uv < 8 ? tr("High") : uv < 11 ? tr("Very high") : tr("Extreme"); }

QString Wx::airLevel(double a)
{
    return a <= 50 ? tr("Good") : a <= 100 ? tr("Moderate") : a <= 150 ? tr("Unhealthy for some") : a <= 200 ? tr("Unhealthy") : a <= 300 ? tr("Very unhealthy") : tr("Hazardous");
}

QDate Wx::today(const QJsonObject &fc) { return QDate::fromString(fc[QLatin1String("current")][QLatin1String("time")].toString().left(10), Qt::ISODate); }

QString Wx::dayName(const QDate &day, const QDate &today)
{
    const qint64 n = today.daysTo(day);
    return n == 0 ? tr("Today") : n == 1 ? tr("Tomorrow") : weekday(day);
}

QString Wx::wet(int c)
{
    if ((c >= 71 && c <= 77) || c == 85 || c == 86)
        return tr("Snow");
    if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82))
        return tr("Rain");
    return c >= 95 ? tr("Thunderstorms") : QString();
}

// "Partly cloudy now. Today: rain, high 18°. Rain likely on Thursday."
QString Wx::summary(const QJsonObject &fc)
{
    const QJsonObject now = fc[QLatin1String("current")].toObject();
    const int hour = now[QLatin1String("time")].toString().mid(11, 2).toInt();
    QString s = tr("%1 now").arg(describe(now[QLatin1String("weather_code")].toInt(), now[QLatin1String("is_day")].toInt()).words);
    const int next = hour >= 15 ? 1 : 0;
    if (days(fc) > next)
        s += (next ? tr(". Tomorrow: %1, high %2") : tr(". Today: %1, high %2"))
                 .arg(describe(int(daily(fc, "weather_code", next)), true).words.toLower(), temp(daily(fc, "temperature_2m_max", next)));
    for (int k = 0; k < days(fc); ++k) {
        const QString what = wet(int(daily(fc, "weather_code", k)));
        if (what.isEmpty() || daily(fc, "precipitation_probability_max", k) < 60)
            continue;
        const qint64 n = today(fc).daysTo(date(fc, k));
        s += tr(". %1 likely %2").arg(what, n == 0 ? tr("today") : n == 1 ? tr("tomorrow") : tr("on %1").arg(weekday(date(fc, k))));
        break;
    }
    return s + QLatin1Char('.');
}

QList<Wx::Warning> Wx::warnings(const QJsonObject &fc)
{
    QList<Warning> out;
    for (int k = 0; k < days(fc) && out.size() < 4; ++k) {
        const QString name = dayName(date(fc, k), today(fc)), on = k <= 1 ? name.toLower() : tr("on %1").arg(name);
        const int code = int(daily(fc, "weather_code", k)), chance = int(daily(fc, "precipitation_probability_max", k));
        const double hi = daily(fc, "temperature_2m_max", k), lo = daily(fc, "temperature_2m_min", k), gust = daily(fc, "wind_gusts_10m_max", k),
                     mm = daily(fc, "precipitation_sum", k), uv = daily(fc, "uv_index_max", k);
        if (code >= 95)
            out.append({tr("Thunderstorms %1").arg(on), tr("%1% chance; lightning, downpours and gusts possible.").arg(chance), true});
        if (hi >= 35)
            out.append({tr("Extreme heat %1").arg(on), tr("A high of %1: drink water and keep out of the midday sun.").arg(temp(hi)), true});
        else if (hi >= 32)
            out.append({tr("Heat %1").arg(on), tr("A high of %1.").arg(temp(hi)), false});
        if (lo <= -10)
            out.append({tr("Severe cold %1").arg(on), tr("Down to %1.").arg(temp(lo)), true});
        else if (lo <= 0)
            out.append({tr("Frost %1").arg(on), tr("Down to %1: ice on roads and plants at risk.").arg(temp(lo)), false});
        if (gust >= 75)
            out.append({tr("Damaging wind %1").arg(on), tr("Gusts up to %1.").arg(wind(gust)), true});
        else if (gust >= 55)
            out.append({tr("Strong wind %1").arg(on), tr("Gusts up to %1.").arg(wind(gust)), false});
        if (mm >= 20 && code < 95)
            out.append({(wet(code) == tr("Snow") ? tr("Heavy snow %1") : tr("Heavy rain %1")).arg(on), tr("About %1 mm; %2% chance.").arg(qRound(mm)).arg(chance), false});
        if (uv >= 8 && k <= 1)
            out.append({tr("Very high UV %1").arg(on), tr("UV index %1: sunscreen and shade at midday.").arg(qRound(uv)), false});
    }
    return out.mid(0, 4);
}

int Wx::hourNow(const QJsonObject &fc)
{
    const QString now = fc[QLatin1String("current")][QLatin1String("time")].toString().left(13);
    const QJsonArray times = fc[QLatin1String("hourly")][QLatin1String("time")].toArray();
    for (int i = 0; i < times.size(); ++i)
        if (times[i].toString().left(13) >= now)
            return i;
    return 0;
}

QList<Wx::Hour> Wx::next24(const QJsonObject &fc)
{
    const QJsonObject h = fc[QLatin1String("hourly")].toObject();
    const int first = hourNow(fc), count = int(h[QLatin1String("time")].toArray().size());
    QList<Hour> out;
    for (int k = first; k < qMin(first + 24, count); ++k)
        out.append({h[QLatin1String("time")][k].toString().mid(11, 5), h[QLatin1String("temperature_2m")][k].toDouble(), h[QLatin1String("precipitation_probability")][k].toInt(),
                    describe(h[QLatin1String("weather_code")][k].toInt(), h[QLatin1String("is_day")][k].toInt()).kind});
    return out;
}

QString Wx::pressureTrend(const QJsonObject &fc)
{
    const int i = hourNow(fc);
    if (i < 3)
        return {};
    const QJsonValue p = fc[QLatin1String("hourly")][QLatin1String("pressure_msl")];
    const double change = p[i].toDouble() - p[i - 3].toDouble();
    return change > 1 ? tr("rising") : change < -1 ? tr("falling") : tr("steady");
}
