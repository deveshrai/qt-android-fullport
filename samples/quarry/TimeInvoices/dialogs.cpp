#include "dialogs.h"

#include "money.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

void setupForm(QFormLayout *form)
{
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignLeft);
}

static QDateEdit *dateEdit(const QDate &d)
{
    auto e = new QDateEdit(d);
    e->setCalendarPopup(true);
    e->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    return e;
}

void fillProjects(QComboBox *box, qint64 select)
{
    box->clear();
    for (const Project &p : Store::projects()) {
        box->addItem(Store::client(p.clientId).name + QStringLiteral(" · ") + p.name, p.id);
        if (p.id == select)
            box->setCurrentIndex(box->count() - 1);
    }
}

// --- Time ---

EntryDialog::EntryDialog(const Entry &entry, QWidget *parent)
    : QDialog(parent), m_entry(entry)
{
    setWindowTitle(entry.id ? tr("Edit time") : tr("Add time"));
    auto form = new QFormLayout;
    setupForm(form);
    m_project = new QComboBox;
    fillProjects(m_project, entry.projectId);
    m_day = dateEdit(entry.day.isValid() ? entry.day : QDate::currentDate());
    m_duration = new QLineEdit(entry.minutes ? Money::hours(entry.minutes) : QString());
    m_duration->setPlaceholderText(tr("1:30, 1.5, 90m or 1h 30m"));
    m_note = new QLineEdit(entry.note);
    m_note->setPlaceholderText(tr("What you did"));
    m_billable = new QCheckBox(tr("Billable"));
    m_billable->setChecked(entry.billable);
    m_hint = new QLabel;
    m_hint->setObjectName(QStringLiteral("muted"));
    form->addRow(tr("Project"), m_project);
    form->addRow(tr("Date"), m_day);
    form->addRow(tr("Time"), m_duration);
    form->addRow(QString(), m_hint);
    form->addRow(tr("Note"), m_note);
    form->addRow(QString(), m_billable);
    if (entry.invoiceId) {
        auto locked = new QLabel(tr("On invoice %1: delete the invoice to change this time.").arg(Store::invoice(entry.invoiceId).number));
        locked->setWordWrap(true);
        form->addRow(locked);
    }

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    m_ok = buttons->button(QDialogButtonBox::Ok);
    m_ok->setText(entry.id ? tr("Save") : tr("Add"));
    if (entry.id && !entry.invoiceId) {
        auto del = buttons->addButton(tr("Delete"), QDialogButtonBox::DestructiveRole);
        connect(del, &QPushButton::clicked, this, [this] { m_deleted = true; accept(); });
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_duration, &QLineEdit::textChanged, this, &EntryDialog::check);
    auto box = new QVBoxLayout(this);
    box->addLayout(form);
    box->addWidget(buttons);
    if (entry.invoiceId)
        for (QWidget *w : {static_cast<QWidget *>(m_project), static_cast<QWidget *>(m_day), static_cast<QWidget *>(m_duration),
                           static_cast<QWidget *>(m_billable)})
            w->setEnabled(false);
    check();
    m_duration->setFocus();
}

void EntryDialog::check()
{
    const int m = Money::parseDuration(m_duration->text());
    m_hint->setText(m_duration->text().isEmpty() ? QString() : m > 0 ? Money::hoursDecimal(m) : tr("Not a length of time"));
    m_ok->setEnabled(m > 0 && m_project->count() > 0);
}

Entry EntryDialog::entry() const
{
    Entry e = m_entry;
    e.projectId = m_project->currentData().toLongLong();
    e.day = m_day->date();
    e.minutes = Money::parseDuration(m_duration->text());
    e.note = m_note->text().trimmed();
    e.billable = m_billable->isChecked();
    return e;
}

// --- Clients ---

ClientDialog::ClientDialog(const Client &client, QWidget *parent)
    : QDialog(parent), m_client(client)
{
    setWindowTitle(client.id ? tr("Edit client") : tr("New client"));
    auto form = new QFormLayout;
    setupForm(form);
    m_name = new QLineEdit(client.name);
    m_contact = new QLineEdit(client.contact);
    m_email = new QLineEdit(client.email);
    m_address = new QPlainTextEdit(client.address);
    m_address->setTabChangesFocus(true);
    m_address->setFixedHeight(fontMetrics().height() * 4);
    m_currency = new QComboBox;
    m_currency->addItems(Money::currencies());
    m_currency->setCurrentText(client.id ? client.currency : Store::setting(QStringLiteral("currency"), QStringLiteral("USD")));
    const qint64 rate = client.id ? client.rate : Store::intSetting(QStringLiteral("default_rate"), 10000);
    m_rate = new QLineEdit(QString::number(rate / 100.0, 'f', 2));
    m_terms = new QSpinBox;
    m_terms->setRange(0, 120);
    m_terms->setSuffix(tr(" days"));
    m_terms->setValue(client.id ? client.terms : Store::intSetting(QStringLiteral("default_terms"), 14));
    m_tax = new QLineEdit(Money::percent(client.id ? client.tax : Store::intSetting(QStringLiteral("default_tax"), 0)));
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Contact"), m_contact);
    form->addRow(tr("Email"), m_email);
    form->addRow(tr("Address"), m_address);
    form->addRow(tr("Currency"), m_currency);
    form->addRow(tr("Hourly rate"), m_rate);
    form->addRow(tr("Payment terms"), m_terms);
    form->addRow(tr("Tax %"), m_tax);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto ok = buttons->button(QDialogButtonBox::Save);
    auto check = [=] { ok->setEnabled(!m_name->text().trimmed().isEmpty()); };
    connect(m_name, &QLineEdit::textChanged, this, check);
    check();
    auto box = new QVBoxLayout(this);
    box->addLayout(form);
    box->addWidget(buttons);
}

Client ClientDialog::client() const
{
    Client c = m_client;
    c.name = m_name->text().trimmed();
    c.contact = m_contact->text().trimmed();
    c.email = m_email->text().trimmed();
    c.address = m_address->toPlainText().trimmed();
    c.currency = m_currency->currentText();
    c.rate = Money::parse(m_rate->text());
    c.terms = m_terms->value();
    c.tax = Money::parsePercent(m_tax->text());
    if (!c.id)
        c.color = Store::colors.at(Store::clients(true).size() % Store::colors.size());
    return c;
}

// --- Projects ---

ProjectDialog::ProjectDialog(const Project &project, QWidget *parent)
    : QDialog(parent), m_project(project)
{
    setWindowTitle(project.id ? tr("Edit project") : tr("New project"));
    auto form = new QFormLayout;
    setupForm(form);
    m_client = new QComboBox;
    for (const Client &c : Store::clients()) {
        m_client->addItem(c.name, c.id);
        if (c.id == project.clientId)
            m_client->setCurrentIndex(m_client->count() - 1);
    }
    m_name = new QLineEdit(project.name);
    m_rate = new QLineEdit(project.rate >= 0 ? QString::number(project.rate / 100.0, 'f', 2) : QString());
    m_rate->setPlaceholderText(tr("The client's rate"));
    m_budget = new QSpinBox;
    m_budget->setRange(0, 10000);
    m_budget->setSuffix(tr(" h"));
    m_budget->setSpecialValueText(tr("No budget"));
    m_budget->setValue(project.budget / 60);
    m_color = new QComboBox;
    for (const QString &c : Store::colors) {
        QPixmap swatch(fontMetrics().height(), fontMetrics().height());
        swatch.fill(QColor(c));
        m_color->addItem(QIcon(swatch), QString(), c);
        if (c == project.color)
            m_color->setCurrentIndex(m_color->count() - 1);
    }
    form->addRow(tr("Client"), m_client);
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Hourly rate"), m_rate);
    form->addRow(tr("Budget"), m_budget);
    form->addRow(tr("Colour"), m_color);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto ok = buttons->button(QDialogButtonBox::Save);
    auto check = [=] { ok->setEnabled(!m_name->text().trimmed().isEmpty() && m_client->count()); };
    connect(m_name, &QLineEdit::textChanged, this, check);
    check();
    auto box = new QVBoxLayout(this);
    box->addLayout(form);
    box->addWidget(buttons);
}

Project ProjectDialog::project() const
{
    Project p = m_project;
    p.clientId = m_client->currentData().toLongLong();
    p.name = m_name->text().trimmed();
    p.rate = m_rate->text().trimmed().isEmpty() ? -1 : Money::parse(m_rate->text());
    p.budget = m_budget->value() * 60;
    p.color = m_color->currentData().toString();
    return p;
}

// --- New invoice ---

NewInvoiceDialog::NewInvoiceDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("New invoice"));
    auto form = new QFormLayout;
    setupForm(form);
    m_client = new QComboBox;
    for (const Client &c : Store::clients())
        m_client->addItem(c.name, c.id);
    const QDate today = QDate::currentDate(), firstThis(today.year(), today.month(), 1);
    m_from = dateEdit(firstThis.addMonths(-1));
    m_to = dateEdit(today);
    m_issued = dateEdit(today);
    m_preview = new QLabel;
    m_preview->setWordWrap(true);
    form->addRow(tr("Client"), m_client);
    form->addRow(tr("Time from"), m_from);
    form->addRow(tr("to"), m_to);
    form->addRow(tr("Issued"), m_issued);
    form->addRow(m_preview);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Create draft"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    for (QDateEdit *e : {m_from, m_to})
        connect(e, &QDateEdit::dateChanged, this, &NewInvoiceDialog::preview);
    connect(m_client, &QComboBox::currentIndexChanged, this, &NewInvoiceDialog::preview);
    auto box = new QVBoxLayout(this);
    box->addLayout(form);
    box->addWidget(buttons);
    m_ok = buttons->button(QDialogButtonBox::Ok);
    preview();
}

void NewInvoiceDialog::preview()
{
    const Client c = Store::client(clientId());
    int minutes = 0;
    qint64 amount = 0;
    for (const Entry &e : Store::entries(m_from->date(), m_to->date())) {
        if (!e.billable || e.invoiceId)
            continue;
        const Project p = Store::project(e.projectId);
        if (p.clientId != c.id)
            continue;
        minutes += e.minutes;
        amount += qint64(e.minutes) * Store::rateOf(p) / 60;
    }
    m_preview->setText(minutes ? tr("%1 of unbilled time, about %2 before tax.").arg(Money::hoursDecimal(minutes), Money::format(amount, c.currency))
                               : tr("No unbilled time for %1 in these dates.").arg(c.name));
    m_ok->setEnabled(minutes > 0);
}

qint64 NewInvoiceDialog::clientId() const { return m_client->currentData().toLongLong(); }
QDate NewInvoiceDialog::from() const { return m_from->date(); }
QDate NewInvoiceDialog::to() const { return m_to->date(); }
QDate NewInvoiceDialog::issued() const { return m_issued->date(); }
