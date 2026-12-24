#include "settingspage.h"

#include "hub.h"

#include <QFileDialog>

using kit::em;

SettingsPage::SettingsPage(Hub *hub, QWidget *parent)
    : ScrollPage(40, parent), m_hub(hub)
{
    column()->addWidget(kit::label(tr("Settings"), Qt::white, 1.8, QFont::Bold));
    auto form = new QWidget;
    m_form.setupUi(form);
    m_form.column->setContentsMargins(0, 0, 0, 0);
    m_form.column->setSpacing(em(0.6));
    m_form.fields->setHorizontalSpacing(em());
    m_form.fields->setVerticalSpacing(em(0.5));
    m_form.demoLabel->setBuddy(m_form.demo);
    for (QLabel *l : {m_form.brokerLabel, m_form.fileLabel}) {
        l->setFont(kit::font(1.1, QFont::Bold));
        l->setContentsMargins(0, em(0.6), 0, 0);
    }
    kit::setInk(m_form.hint, kit::colors().muted);
    kit::setPrimary(m_form.connectButton);
    column()->addWidget(form);

    connect(m_form.tls, &QCheckBox::clicked, this, [this](bool on) { m_form.port->setText(on ? QStringLiteral("8883") : QStringLiteral("1883")); });
    connect(m_form.connectButton, &QPushButton::clicked, this, &SettingsPage::apply);
    connect(m_form.chooseCa, &QPushButton::clicked, this, [this] {
        const QUrl file = QFileDialog::getOpenFileUrl(window(), tr("CA file"), {}, tr("Certificates (*.crt *.pem);;All files (*)"));
        if (!file.isEmpty())
            m_hub->setBroker({{QStringLiteral("caFile"), file.isLocalFile() ? file.toLocalFile() : file.toString()}});
    });
    connect(m_form.saveFile, &QPushButton::clicked, this, [this] {
        const QUrl file = QFileDialog::getSaveFileUrl(window(), tr("Save the dashboard"), QUrl(QStringLiteral("dashboard.json")), tr("Dashboards (*.json)"));
        if (file.isEmpty())
            return;
        const QString error = m_hub->saveDashboard(file);
        m_form.note->setText(error.isEmpty() ? tr("Saved (without the password).") : error);
    });
    connect(m_form.openFile, &QPushButton::clicked, this, [this] {
        const QUrl file = QFileDialog::getOpenFileUrl(window(), tr("Open a dashboard"), {}, tr("Dashboards (*.json);;All files (*)"));
        if (file.isEmpty())
            return;
        const QString error = m_hub->openDashboard(file);
        m_form.note->setText(error.isEmpty() ? tr("Opened.") : error);
    });
    auto status = [this] {
        m_form.status->setText(m_hub->status());
        kit::setInk(m_form.status, m_hub->online() ? QColor(0x86, 0xef, 0xac) : QColor(0xfc, 0xd3, 0x4d));
    };
    connect(hub, &Hub::statusChanged, this, status);
    connect(hub, &Hub::brokerChanged, this, &SettingsPage::load);
    status();
    load();
}

void SettingsPage::load()
{
    const QVariantMap b = m_hub->broker();
    auto text = [&b](const char *key) { return b.value(QLatin1String(key)).toString(); };
    m_form.demo->setChecked(b.value(QStringLiteral("demo")).toBool());
    m_form.host->setText(text("host"));
    m_form.port->setText(text("port"));
    m_form.tls->setChecked(b.value(QStringLiteral("tls")).toBool());
    m_form.user->setText(text("user"));
    m_form.password->setText(text("password"));
    m_form.clientId->setText(text("clientId"));
    m_form.topics->setText(text("topics"));
    const QString ca = text("caFile");
    m_form.caFile->setText(ca.isEmpty() ? tr("the system's") : ca.section(QLatin1Char('/'), -1));
}

void SettingsPage::apply()
{
    const int port = m_form.port->text().toInt();
    m_hub->setBroker({{QStringLiteral("demo"), m_form.demo->isChecked()},
                      {QStringLiteral("host"), m_form.host->text().trimmed()},
                      {QStringLiteral("port"), port > 0 ? port : 1883},
                      {QStringLiteral("tls"), m_form.tls->isChecked()},
                      {QStringLiteral("user"), m_form.user->text()},
                      {QStringLiteral("password"), m_form.password->text()},
                      {QStringLiteral("clientId"), m_form.clientId->text().trimmed()},
                      {QStringLiteral("topics"), m_form.topics->text().trimmed()}});
}
