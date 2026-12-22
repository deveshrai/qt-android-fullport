#include "demohome.h"

#include <cmath>

double DemoHome::noise()
{
    m_seed ^= m_seed << 13;
    m_seed ^= m_seed >> 7;
    m_seed ^= m_seed << 17;
    return double(m_seed % 10000) / 10000.0 - 0.5;
}

static QByteArray num(double v, int decimals) { return QByteArray::number(v, 'f', decimals); }

QList<DemoHome::Message> DemoHome::retained()
{
    QList<Message> v = step(0);
    v.append({QStringLiteral("home/porch/light"), m_porch ? "ON" : "OFF", true});
    v.append({QStringLiteral("home/kitchen/dimmer"), num(m_dimmer, 0), true});
    v.append({QStringLiteral("home/front/door"), m_doorOpen ? "open" : "closed", true});
    return v;
}

QList<DemoHome::Message> DemoHome::step(double dt)
{
    m_t += dt;
    const double t = m_t;
    const double temp = 21.0 + 1.2 * std::sin(t / 90.0) + noise() * 0.2;
    const double hum = 48.0 + 6.0 * std::cos(t / 140.0) + noise();
    const double bed = 19.0 + 0.8 * std::sin(t / 120.0);
    const double solar = std::max(0.0, 1800.0 + 1200.0 * std::sin(t / 200.0) + noise() * 150.0);
    const double power = 650.0 + 400.0 * std::abs(std::sin(t / 45.0)) + (m_porch ? 12.0 : 0.0) + m_dimmer * 0.6 + noise() * 80.0;
    // Now and then the freezer door is left open for a while.
    const bool warming = std::sin(t / 300.0) > 0.93;
    m_freezer = warming ? std::min(m_freezer + dt * 0.25, -4.0) : std::max(m_freezer - dt * 0.1, -18.5);
    QList<Message> v{
        {QStringLiteral("home/living/temperature"), num(temp, 1), true},
        {QStringLiteral("home/bedroom/climate"), "{\"temperature\":" + num(bed, 1) + ",\"humidity\":" + num(hum, 0) + "}", true},
        {QStringLiteral("home/energy/power"), num(power, 0), false},
        {QStringLiteral("home/solar"), "{\"watts\":" + num(solar, 0) + ",\"today_kwh\":" + num(6.0 + t / 600.0, 1) + "}", false},
        {QStringLiteral("home/kitchen/freezer"), num(m_freezer + noise() * 0.2, 1), true},
    };
    // The front door opens and closes once in a while.
    if (dt > 0 && noise() > 0.47) {
        m_doorOpen = !m_doorOpen;
        v.append({QStringLiteral("home/front/door"), m_doorOpen ? "open" : "closed", true});
    }
    return v;
}

QList<DemoHome::Message> DemoHome::receive(const QString &topic, const QByteArray &payload)
{
    if (topic == u"home/porch/light/set" || topic == u"home/porch/light") {
        m_porch = payload.trimmed().compare("ON", Qt::CaseInsensitive) == 0;
        return {{QStringLiteral("home/porch/light"), m_porch ? "ON" : "OFF", true}};
    }
    if (topic == u"home/kitchen/dimmer/set" || topic == u"home/kitchen/dimmer") {
        bool ok = false;
        const double v = payload.trimmed().toDouble(&ok);
        if (ok)
            m_dimmer = std::clamp(v, 0.0, 100.0);
        return {{QStringLiteral("home/kitchen/dimmer"), num(m_dimmer, 0), true}};
    }
    return {{topic, payload, false}};
}
