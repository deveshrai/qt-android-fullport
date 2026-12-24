#include "historypage.h"

#include "charts.h"
#include "service.h"

#include <QJsonArray>
#include <QLocale>
#include <QVBoxLayout>

#include <algorithm>

using kit::em;

static const QColor kQuiet(0x94, 0xa3, 0xb8);

HistoryPage::HistoryPage(Service *service, QWidget *parent)
    : ScrollPage(56, parent), m_service(service)
{
    m_title = kit::label({}, Qt::white, 1.6, QFont::Bold);
    m_note = kit::wrapped({}, kQuiet);
    column()->addWidget(m_title);
    column()->addWidget(m_note);
    m_yearsPanel = new GlassCard(tr("%1, year by year").arg(QLocale().toString(QDate::currentDate(), QStringLiteral("d MMMM"))));
    m_years = new YearsView;
    m_records = kit::wrapped({}, QColor(0xfb, 0xbf, 0x24));
    m_yearsPanel->body()->addWidget(m_years);
    m_yearsPanel->body()->addWidget(m_records);
    column()->addWidget(m_yearsPanel);
    m_monthPanel = new GlassCard(tr("Last 30 days: highs against the usual"));
    m_month = new Sparkline(7);
    m_monthPanel->body()->addWidget(m_month);
    m_monthPanel->body()->addWidget(kit::wrapped(tr("Yellow: the day's high · Blue: the usual for that date (20-year average)"), kQuiet, 0.85));
    column()->addWidget(m_monthPanel);
    connect(service, &Service::placeChanged, this, [this] {
        if (isVisible())
            load();
    });
    connect(service, &Service::changed, this, &HistoryPage::refresh);
    refresh();
}

void HistoryPage::showEvent(QShowEvent *event)
{
    ScrollPage::showEvent(event);
    load();
}

void HistoryPage::load()
{
    const Place place = m_service->place();
    if (place.id.isEmpty() || place.id == m_loadedFor)
        return;
    m_loadedFor = place.id;
    m_days.clear();
    m_note->setText(tr("Loading 20 years…"));
    refresh();
    const QDate today = QDate::currentDate();
    m_service->get(Service::archiveUrl(place, today.addYears(-20), today.addDays(-6)), this, // the archive runs a few days behind
                   [this, id = place.id](const QJsonDocument &json, const QString &error) {
        if (id != m_loadedFor)
            return;
        m_note->setText(error);
        if (!error.isEmpty())
            m_loadedFor.clear(); // so that it can be tried again
        const QJsonValue daily = json[QLatin1String("daily")];
        const QJsonArray times = daily[QLatin1String("time")].toArray(), hi = daily[QLatin1String("temperature_2m_max")].toArray(),
                         lo = daily[QLatin1String("temperature_2m_min")].toArray();
        for (int i = 0; i < times.size(); ++i)
            if (!hi[i].isNull() && !lo[i].isNull())
                m_days.append({QDate::fromString(times[i].toString(), Qt::ISODate), hi[i].toDouble(), lo[i].toDouble()});
        refresh();
    });
}

void HistoryPage::refresh()
{
    m_title->setText(tr("History for %1").arg(m_service->place().name));
    m_note->setVisible(!m_note->text().isEmpty());
    m_yearsPanel->setVisible(!m_days.isEmpty());
    m_monthPanel->setVisible(!m_days.isEmpty());
    if (m_days.isEmpty())
        return;

    const QDate today = QDate::currentDate();
    QList<Range> years;
    QHash<int, std::pair<double, int>> highs; // by month and day: their sum and count
    auto key = [](const QDate &d) { return d.month() * 100 + d.day(); };
    for (const Day &d : std::as_const(m_days)) {
        highs[key(d.date)].first += d.hi;
        ++highs[key(d.date)].second;
        if (key(d.date) == key(today))
            years.append({QString::number(d.date.year()), {}, d.lo, d.hi, {}});
    }
    if (!years.isEmpty()) {
        const auto warmest = std::max_element(years.cbegin(), years.cend(), [](const Range &a, const Range &b) { return a.hi < b.hi; });
        const auto coldest = std::min_element(years.cbegin(), years.cend(), [](const Range &a, const Range &b) { return a.lo < b.lo; });
        m_records->setText(tr("Records: highest %1 in %2, lowest %3 in %4").arg(Wx::temp(warmest->hi), warmest->name, Wx::temp(coldest->lo), coldest->name));
    }
    const QJsonValue daily = m_service->entry().forecast[QLatin1String("daily")];
    if (daily.isObject())
        years.append({tr("Today"), {}, daily[QLatin1String("temperature_2m_min")][0].toDouble(), daily[QLatin1String("temperature_2m_max")][0].toDouble(), {}, true});
    m_years->setYears(years);

    QList<double> actual, usual;
    for (qsizetype i = qMax<qsizetype>(0, m_days.size() - 30); i < m_days.size(); ++i) {
        const auto [sum, count] = highs.value(key(m_days.at(i).date));
        actual << m_days.at(i).hi;
        usual << sum / count;
    }
    m_month->setValues(actual, usual);
}
