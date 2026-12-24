#include "alertspage.h"

#include "service.h"
#include "wx.h"

#include <QJsonArray>
#include <QVBoxLayout>

using kit::em;

static const QColor kQuiet(0x94, 0xa3, 0xb8);

AlertsPage::AlertsPage(Service *service, QWidget *parent)
    : ScrollPage(50, parent), m_service(service), m_official(new QVBoxLayout), m_derived(new QVBoxLayout)
{
    column()->setSpacing(em(0.7));
    m_title = kit::label({}, Qt::white, 1.6, QFont::Bold);
    m_officialTitle = kit::label(tr("Official"), kQuiet, 1, QFont::Bold);
    m_note = kit::wrapped({}, kQuiet);
    m_official->setSpacing(em(0.5));
    m_derived->setSpacing(em(0.5));
    QLabel *ours = kit::label(tr("From the forecast"), kQuiet, 1, QFont::Bold);
    ours->setContentsMargins(0, em(0.5), 0, 0);
    column()->addWidget(m_title);
    column()->addWidget(m_officialTitle);
    column()->addWidget(m_note);
    column()->addLayout(m_official);
    column()->addWidget(ours);
    column()->addLayout(m_derived);
    connect(service, &Service::changed, this, &AlertsPage::refresh);
    connect(service, &Service::placeChanged, this, &AlertsPage::load);
    connect(service, &Service::officialAlertsChanged, this, &AlertsPage::load);
    load();
    refresh();
}

static QWidget *warning(const QString &title, const QString &detail, const QColor &fill, const QColor &border, const QColor &ink)
{
    auto box = new Card;
    box->setFill(fill, border);
    box->body()->setContentsMargins(em(0.7), em(0.5), em(0.7), em(0.5));
    box->body()->setSpacing(em(0.2));
    QLabel *head = kit::wrapped(title, Qt::white);
    head->setFont(kit::font(1, QFont::Bold));
    box->body()->addWidget(head);
    if (!detail.isEmpty())
        box->body()->addWidget(kit::wrapped(detail, ink));
    return box;
}

void AlertsPage::load()
{
    const Place place = m_service->place();
    kit::clear(m_official);
    m_officialTitle->setVisible(m_service->officialAlerts());
    m_note->setVisible(m_service->officialAlerts() && !place.id.isEmpty());
    m_loadedFor = place.id;
    if (place.id.isEmpty() || !m_service->officialAlerts())
        return;
    if (place.country != u"US") {
        m_note->setText(tr("Official alerts are for places in the US (NOAA)."));
        return;
    }
    m_note->setText(tr("Loading…"));
    m_service->get(Service::alertsUrl(place), this, [this, id = place.id](const QJsonDocument &json, const QString &error) {
        if (id != m_loadedFor)
            return; // another place since
        kit::clear(m_official);
        const QJsonArray alerts = json[QLatin1String("features")].toArray();
        for (const QJsonValue &v : alerts) {
            const QJsonValue a = v[QLatin1String("properties")];
            const QString severity = a[QLatin1String("severity")].toString();
            const QColor fill = severity == u"Extreme" || severity == u"Severe" ? QColor(0x7f, 0x1d, 0x1d) : QColor(0x78, 0x35, 0x0f);
            m_official->addWidget(warning(a[QLatin1String("event")].toString(), a[QLatin1String("headline")].toString(), fill, fill, QColor(0xfd, 0xe6, 0x8a)));
        }
        m_note->setText(!error.isEmpty() ? error : tr("No official alerts in effect."));
        m_note->setVisible(alerts.isEmpty());
    });
}

void AlertsPage::refresh()
{
    m_title->setText(tr("Alerts for %1").arg(m_service->place().name));
    kit::clear(m_derived);
    const QJsonObject fc = m_service->entry().forecast;
    const QList<Wx::Warning> warnings = fc.isEmpty() ? QList<Wx::Warning>() : Wx::warnings(fc);
    if (warnings.isEmpty())
        m_derived->addWidget(kit::wrapped(tr("Nothing to worry about in the next week."), kQuiet));
    for (const Wx::Warning &w : warnings)
        m_derived->addWidget(warning((w.severe ? QStringLiteral("⚠ ") : QString()) + w.title, w.detail, w.severe ? QColor(0x7f, 0x1d, 0x1d) : QColor(0x42, 0x20, 0x06),
                                     w.severe ? QColor(0xef, 0x44, 0x44) : QColor(0xf5, 0x9e, 0x0b), QColor(0xe5, 0xe7, 0xeb)));
}
