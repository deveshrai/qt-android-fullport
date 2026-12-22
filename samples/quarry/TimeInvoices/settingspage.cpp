// Your business (on every invoice), defaults for new clients and invoices, export, backup.
#include "pages.h"

#include "dialogs.h"
#include "money.h"
#include "store.h"
#include "widgets.h"

#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStandardPaths>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    const int e = em(this);
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    touchScroll(scroll);
    auto content = new QWidget;
    content->setMaximumWidth(e * 40);
    scroll->setWidget(content);
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll);
    auto col = new QVBoxLayout(content);
    col->setContentsMargins(e, e, e, e);
    col->setSpacing(e);
    col->addWidget(pageTitle(tr("Settings")));

    auto business = new Card(tr("Your business"));
    auto form = new QFormLayout;
    setupForm(form);
    m_name = new QLineEdit;
    m_email = new QLineEdit;
    m_address = new QPlainTextEdit;
    m_address->setFixedHeight(e * 4);
    m_address->setTabChangesFocus(true);
    m_logo = new QLabel;
    m_logo->setObjectName(QStringLiteral("muted"));
    auto chooseLogo = new QPushButton(tr("Choose…"));
    auto removeLogo = new QPushButton(tr("Remove"));
    auto logoRow = new QHBoxLayout;
    logoRow->addWidget(m_logo, 1);
    logoRow->addWidget(chooseLogo);
    logoRow->addWidget(removeLogo);
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Email"), m_email);
    form->addRow(tr("Address"), m_address);
    form->addRow(tr("Logo"), logoRow);
    business->body()->addLayout(form);
    col->addWidget(business);

    auto defaults = new Card(tr("Invoices and defaults"));
    auto form2 = new QFormLayout;
    setupForm(form2);
    m_currency = new QComboBox;
    m_currency->addItems(Money::currencies());
    m_format = new QLineEdit;
    m_format->setToolTip(tr("{year} and {n} are replaced"));
    m_next = new QSpinBox;
    m_next->setRange(1, 999999);
    m_terms = new QSpinBox;
    m_terms->setRange(0, 120);
    m_terms->setSuffix(tr(" days"));
    m_rate = new QLineEdit;
    m_tax = new QLineEdit;
    m_goal = new QLineEdit;
    m_notes = new QPlainTextEdit;
    m_notes->setFixedHeight(e * 3.5);
    m_notes->setTabChangesFocus(true);
    form2->addRow(tr("Your currency"), m_currency);
    form2->addRow(tr("Number format"), m_format);
    form2->addRow(tr("Next number"), m_next);
    form2->addRow(tr("Payment terms"), m_terms);
    form2->addRow(tr("Hourly rate"), m_rate);
    form2->addRow(tr("Tax %"), m_tax);
    form2->addRow(tr("Weekly goal (h)"), m_goal);
    form2->addRow(tr("Invoice notes"), m_notes);
    defaults->body()->addLayout(form2);
    col->addWidget(defaults);

    auto data = new Card(tr("Your data"));
    auto where = new QLabel(tr("Kept on this device in %1").arg(Store::path()));
    where->setWordWrap(true);
    where->setObjectName(QStringLiteral("muted"));
    where->setTextInteractionFlags(Qt::TextSelectableByMouse);
    data->body()->addWidget(where);
    auto exportTime = new QPushButton(tr("Export time (CSV)"));
    auto exportInvoices = new QPushButton(tr("Export invoices (CSV)"));
    auto backupButton = new QPushButton(tr("Back up database"));
    m_delete = new QPushButton(tr("Delete all data"));
    m_delete->setObjectName(QStringLiteral("danger"));
    auto sample = new QPushButton(tr("Load sample data"));
    for (QPushButton *b : {exportTime, exportInvoices, backupButton, sample, m_delete})
        data->body()->addWidget(b);
    col->addWidget(data);
    col->addStretch(1);

    auto saveText = [this](const char *key, QLineEdit *edit) {
        connect(edit, &QLineEdit::editingFinished, this, [this, key, edit] {
            Store::setSetting(QString::fromLatin1(key), edit->text().trimmed());
            emit changed();
        });
    };
    saveText("business_name", m_name);
    saveText("business_email", m_email);
    saveText("number_format", m_format);
    connect(m_address, &QPlainTextEdit::textChanged, this, [this] { Store::setSetting(QStringLiteral("business_address"), m_address->toPlainText()); });
    connect(m_notes, &QPlainTextEdit::textChanged, this, [this] { Store::setSetting(QStringLiteral("default_notes"), m_notes->toPlainText()); });
    connect(m_currency, &QComboBox::textActivated, this, [this](const QString &c) {
        Store::setSetting(QStringLiteral("currency"), c);
        emit changed();
    });
    connect(m_next, &QSpinBox::valueChanged, this, [](int v) { Store::setSetting(QStringLiteral("next_number"), QString::number(v)); });
    connect(m_terms, &QSpinBox::valueChanged, this, [](int v) { Store::setSetting(QStringLiteral("default_terms"), QString::number(v)); });
    connect(m_rate, &QLineEdit::editingFinished, this, [this] { Store::setSetting(QStringLiteral("default_rate"), QString::number(Money::parse(m_rate->text()))); });
    connect(m_tax, &QLineEdit::editingFinished, this, [this] { Store::setSetting(QStringLiteral("default_tax"), QString::number(Money::parsePercent(m_tax->text()))); });
    connect(m_goal, &QLineEdit::editingFinished, this, [this] {
        Store::setSetting(QStringLiteral("weekly_goal"), QString::number(std::max(0, m_goal->text().toInt())));
        emit changed();
    });
    connect(chooseLogo, &QPushButton::clicked, this, [this] {
        const QString file = QFileDialog::getOpenFileName(this, tr("Logo"), QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
                                                          tr("Images (*.png *.jpg *.jpeg *.svg)"));
        if (file.isEmpty())
            return;
        // A copy in the app's data, so it's still there when the original moves.
        const QImage image(file);
        if (image.isNull()) {
            QMessageBox::warning(this, tr("Logo"), tr("That file isn't an image Qt can read."));
            return;
        }
        const QString kept = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logo.png");
        image.save(kept);
        Store::setSetting(QStringLiteral("logo"), kept);
        refresh();
    });
    connect(removeLogo, &QPushButton::clicked, this, [this] {
        Store::setSetting(QStringLiteral("logo"), QString());
        refresh();
    });
    connect(exportTime, &QPushButton::clicked, this, [this] { exportCsv(true); });
    connect(exportInvoices, &QPushButton::clicked, this, [this] { exportCsv(false); });
    connect(backupButton, &QPushButton::clicked, this, &SettingsPage::backup);
    connect(sample, &QPushButton::clicked, this, [this] {
        Store::loadSample(QDate::currentDate());
        emit changed();
    });
    connect(m_delete, &QPushButton::clicked, this, [this] {
        // Press twice: the first press asks.
        if (++m_deletePresses < 2) {
            m_delete->setText(tr("Press again to delete everything"));
            return;
        }
        m_deletePresses = 0;
        m_delete->setText(tr("Delete all data"));
        Store::deleteAll();
        emit changed();
    });
}

void SettingsPage::refresh()
{
    const QSignalBlocker b1(m_address), b2(m_notes), b3(m_next), b4(m_terms);
    m_name->setText(Store::setting(QStringLiteral("business_name")));
    m_email->setText(Store::setting(QStringLiteral("business_email")));
    if (m_address->toPlainText() != Store::setting(QStringLiteral("business_address")))
        m_address->setPlainText(Store::setting(QStringLiteral("business_address")));
    const QString logo = Store::setting(QStringLiteral("logo"));
    m_logo->setText(logo.isEmpty() ? tr("None") : QImage(logo).isNull() ? tr("Missing") : tr("Set"));
    m_currency->setCurrentText(Store::setting(QStringLiteral("currency"), QStringLiteral("USD")));
    m_format->setText(Store::setting(QStringLiteral("number_format"), QStringLiteral("INV-{year}-{n}")));
    m_next->setValue(Store::intSetting(QStringLiteral("next_number"), 1));
    m_terms->setValue(Store::intSetting(QStringLiteral("default_terms"), 14));
    m_rate->setText(QString::number(Store::intSetting(QStringLiteral("default_rate"), 10000) / 100.0, 'f', 2));
    m_tax->setText(Money::percent(Store::intSetting(QStringLiteral("default_tax"), 0)));
    m_goal->setText(QString::number(Store::intSetting(QStringLiteral("weekly_goal"), 30)));
    const QString notes = Store::setting(QStringLiteral("default_notes"), QStringLiteral("Thank you for your business."));
    if (m_notes->toPlainText() != notes)
        m_notes->setPlainText(notes);
    m_deletePresses = 0;
    m_delete->setText(tr("Delete all data"));
}

void SettingsPage::exportCsv(bool time)
{
    const QString name = time ? QStringLiteral("time.csv") : QStringLiteral("invoices.csv");
    const QString file = QFileDialog::getSaveFileName(this, tr("Export"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QLatin1Char('/') + name,
                                                      tr("CSV (*.csv)"));
    if (file.isEmpty())
        return;
    QFile out(file);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Export"), out.errorString());
        return;
    }
    out.write((time ? Store::exportTimeCsv() : Store::exportInvoicesCsv()).toUtf8());
}

void SettingsPage::backup()
{
    const QString file = QFileDialog::getSaveFileName(this, tr("Back up database"),
                                                      QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/time-invoices-backup.db"),
                                                      tr("SQLite database (*.db)"));
    if (file.isEmpty())
        return;
    const QString error = Store::backup(file);
    if (!error.isEmpty())
        QMessageBox::warning(this, tr("Back up database"), error);
}
