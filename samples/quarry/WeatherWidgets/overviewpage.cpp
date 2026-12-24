#include "overviewpage.h"

#include "charts.h"
#include "service.h"

#include <QGridLayout>
#include <QJsonArray>
#include <QPainter>
#include <QStackedLayout>

using kit::em;

static const QColor kSoft(0xcb, 0xd5, 0xe1), kQuiet(0x94, 0xa3, 0xb8);

OverviewPage::OverviewPage(Service *service, QWidget *parent)
    : QWidget(parent), m_service(service), m_page(new ScrollPage)
{
    auto stack = new QStackedLayout(this);
    m_wait = kit::wrapped({}, kSoft);
    m_wait->setAlignment(Qt::AlignCenter);
    stack->addWidget(m_wait);
    stack->addWidget(m_page);
    QVBoxLayout *col = m_page->column();

    // Now.
    auto now = new QHBoxLayout;
    now->setSpacing(em());
    m_icon = kit::label({}, {}, 4);
    auto place = new QVBoxLayout;
    place->setSpacing(0);
    m_name = new ElideLabel({}, Qt::white, 1.6, QFont::Bold);
    m_region = new ElideLabel({}, kSoft, 0.9);
    m_temp = kit::label({}, Qt::white, 4.2, QFont::Light);
    place->addWidget(m_name);
    place->addWidget(m_region);
    place->addWidget(m_temp);
    auto sky = new QVBoxLayout;
    sky->setSpacing(em(0.2));
    m_sky = new ElideLabel({}, Qt::white, 1.3);
    m_feels = kit::label({}, kSoft);
    m_range = kit::label({}, kSoft);
    sky->addStretch();
    sky->addWidget(m_sky);
    sky->addWidget(m_feels);
    sky->addWidget(m_range);
    sky->addSpacing(em(0.6));
    now->addWidget(m_icon);
    now->addLayout(place, 3);
    now->addLayout(sky, 4);
    col->addLayout(now);
    m_summary = kit::wrapped({}, QColor(0xe2, 0xe8, 0xf0), 1.1);
    m_age = kit::label({}, kQuiet, 0.85);
    auto words = new QVBoxLayout;
    words->setSpacing(em(0.2));
    words->addWidget(m_summary);
    words->addWidget(m_age);
    col->addLayout(words);

    // The next 24 hours.
    auto hours = new GlassCard(tr("Next 24 hours"));
    m_line = new Sparkline(4);
    m_hours = new HoursView;
    auto strip = new QScrollArea;
    strip->setWidget(m_hours);
    strip->setWidgetResizable(true);
    strip->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    strip->setFixedHeight(em(5) + em(0.6));
    m_hours->setAutoFillBackground(false);
    kit::fingerScroll(strip);
    hours->body()->addWidget(m_line);
    hours->body()->addWidget(strip);
    col->addWidget(hours);

    // The week, and the details beside it when there's room.
    m_halves = new QHBoxLayout;
    m_halves->setSpacing(em());
    auto week = new GlassCard(tr("This week"));
    m_week = new WeekView;
    week->body()->addWidget(m_week);
    week->body()->addStretch();
    m_halves->addWidget(week, 1);
    auto details = new QGridLayout;
    details->setSpacing(em());
    const QStringList names{tr("Humidity"), tr("Wind"), tr("Pressure"), tr("UV index"), tr("Visibility"), tr("Air quality")};
    for (int i = 0; i < names.size(); ++i) {
        auto tile = new GlassCard(names.at(i));
        Tile t{new ElideLabel({}, Qt::white, 1.6), kit::wrapped({}, kQuiet, 0.9)};
        tile->body()->addWidget(t.big);
        tile->body()->addWidget(t.small);
        tile->body()->addStretch();
        m_tiles << t;
        details->addWidget(tile, i / 2, i % 2);
    }
    details->setColumnStretch(0, 1);
    details->setColumnStretch(1, 1);
    m_halves->addLayout(details, 1);
    col->addLayout(m_halves);

    connect(m_page, &ScrollPage::widthChanged, this, [this](int width) {
        m_halves->setDirection(width >= em(38) ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    });
    connect(service, &Service::changed, this, &OverviewPage::refresh);
    refresh();
}

void OverviewPage::refresh()
{
    const Place place = m_service->place();
    const Entry entry = m_service->entry();
    const QJsonObject fc = entry.forecast;
    const QJsonValue now = fc[QLatin1String("current")], daily = fc[QLatin1String("daily")];
    static_cast<QStackedLayout *>(layout())->setCurrentIndex(fc.isEmpty() ? 0 : 1);
    m_wait->setText(place.id.isEmpty() ? tr("Add a place") : tr("Getting the forecast for %1…").arg(place.name));
    auto value = [&now](const char *key) { return now[QLatin1String(key)].toDouble(); };
    auto day = [&daily](const char *key, int i) { return daily[QLatin1String(key)][i].toDouble(); };
    const Wx::Sky sky = Wx::describe(now[QLatin1String("weather_code")].toInt(3), now[QLatin1String("is_day")].toInt(1));
    m_colors = Wx::colors(sky.kind);
    update();
    if (fc.isEmpty())
        return;

    m_icon->setText(Wx::icon(sky.kind));
    m_name->setText(place.name);
    m_region->setText(place.region);
    m_temp->setText(Wx::temp(value("temperature_2m")));
    m_sky->setText(sky.words);
    m_feels->setText(tr("Feels like %1").arg(Wx::temp(value("apparent_temperature"))));
    m_range->setText(tr("H %1 · L %2").arg(Wx::temp(day("temperature_2m_max", 0)), Wx::temp(day("temperature_2m_min", 0))));
    m_summary->setText(Wx::summary(fc));
    m_age->setText(tr("Updated %1").arg(Service::age(entry.fetched)));

    const QList<Wx::Hour> hours = Wx::next24(fc);
    QList<double> temps;
    for (const Wx::Hour &h : hours)
        temps << h.temp;
    m_line->setValues(temps);
    m_hours->setHours(hours);

    QList<Range> week;
    const QJsonArray days = daily[QLatin1String("time")].toArray();
    for (int i = 0; i < qMin(7, int(days.size())); ++i) {
        const int chance = int(day("precipitation_probability_max", i));
        week.append({Wx::dayName(QDate::fromString(days[i].toString(), Qt::ISODate), Wx::today(fc)), chance >= 30 ? QStringLiteral("%1%").arg(chance) : QString(),
                     day("temperature_2m_min", i), day("temperature_2m_max", i), Wx::icon(Wx::describe(int(day("weather_code", i)), true).kind), i == 0});
    }
    m_week->setDays(week, value("temperature_2m"));

    auto tile = [this](int i, const QString &big, const QString &small) {
        m_tiles.at(i).big->setText(big);
        m_tiles.at(i).small->setText(small);
    };
    auto clock = [&daily](const char *key) { return daily[QLatin1String(key)][0].toString().mid(11, 5); };
    tile(0, QStringLiteral("%1%").arg(qRound(value("relative_humidity_2m"))), tr("Dew point %1").arg(Wx::temp(value("dew_point_2m"))));
    tile(1, Wx::wind(value("wind_speed_10m")), tr("From the %1 · gusts %2").arg(Wx::compass(value("wind_direction_10m")), Wx::wind(value("wind_gusts_10m"))));
    tile(2, Wx::pressure(value("pressure_msl")), Wx::pressureTrend(fc));
    tile(3, QStringLiteral("%1 · %2").arg(qRound(value("uv_index"))).arg(Wx::uvLevel(value("uv_index"))), tr("Sunrise %1 · sunset %2").arg(clock("sunrise"), clock("sunset")));
    const double visibility = value("visibility"), rain = value("precipitation");
    tile(4, QStringLiteral("%1 km").arg(visibility / 1000, 0, 'f', visibility < 10000 ? 1 : 0), rain > 0 ? tr("%1 mm in the last hour").arg(rain) : tr("No precipitation"));
    const QJsonObject air = entry.air[QLatin1String("current")].toObject();
    const double aqi = air[QLatin1String("us_aqi")].toDouble();
    tile(5, air.isEmpty() ? QStringLiteral("–") : QStringLiteral("%1 · %2").arg(qRound(aqi)).arg(Wx::airLevel(aqi)),
         air.isEmpty() ? tr("Not available") : tr("PM2.5 %1 µg/m³").arg(qRound(air[QLatin1String("pm2_5")].toDouble())));
}

void OverviewPage::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    QLinearGradient sky(0, 0, 0, height());
    sky.setColorAt(0, m_colors.first);
    sky.setColorAt(1, m_colors.second);
    p.fillRect(rect(), sky);
}
