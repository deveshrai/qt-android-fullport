#include "settingspage.h"

#include "service.h"
#include "wx.h"

using kit::em;

SettingsPage::SettingsPage(Service *service, QWidget *parent)
    : ScrollPage(38, parent)
{
    column()->addWidget(kit::label(tr("Settings"), Qt::white, 1.6, QFont::Bold));
    auto form = new QWidget;
    m_form.setupUi(form);
    m_form.column->setContentsMargins(0, 0, 0, 0);
    m_form.column->setSpacing(em(1.5));
    m_form.fields->setHorizontalSpacing(em());
    m_form.fields->setVerticalSpacing(em(0.8));
    m_form.fields->setRowWrapPolicy(QFormLayout::DontWrapRows);
    kit::setInk(m_form.credits, kit::colors().muted);
    column()->addWidget(form);

    static const QList<int> minutes{10, 15, 30, 60};
    m_form.temperature->setItems({QStringLiteral("°C"), QStringLiteral("°F")});
    m_form.wind->setItems({QStringLiteral("km/h"), QStringLiteral("mph"), QStringLiteral("m/s"), QStringLiteral("kn")});
    m_form.pressure->setItems({QStringLiteral("hPa"), QStringLiteral("inHg")});
    QStringList every;
    for (int m : minutes)
        every << tr("%1 min").arg(m);
    m_form.refresh->setItems(every);
    m_form.temperature->setCurrent(Wx::tempUnit);
    m_form.wind->setCurrent(Wx::windUnit);
    m_form.pressure->setCurrent(Wx::pressureUnit);
    m_form.refresh->setCurrent(qMax(0, int(minutes.indexOf(service->refreshMinutes()))));
    m_form.alerts->setChecked(service->officialAlerts());
    for (Segmented *s : {m_form.temperature, m_form.wind, m_form.pressure})
        connect(s, &Segmented::chosen, this, [this, service] { service->setUnits(m_form.temperature->current(), m_form.wind->current(), m_form.pressure->current()); });
    connect(m_form.refresh, &Segmented::chosen, this, [service](int i) { service->setRefreshMinutes(minutes.at(i)); });
    connect(m_form.alerts, &Switch::toggled, service, &Service::setOfficialAlerts);
}
