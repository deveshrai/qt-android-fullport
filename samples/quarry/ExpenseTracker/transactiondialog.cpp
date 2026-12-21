#include "transactiondialog.h"
#include "ui_transactiondialog.h"

#include "money.h"

#include <QPushButton>

TransactionDialog::TransactionDialog(const Store::Tx &tx, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::TransactionDialog)
    , m_tx(tx)
{
    ui->setupUi(this);
    setWindowTitle(tx.id ? tr("Edit transaction") : tr("New transaction"));
    for (const char *code : {"USD", "EUR", "GBP"})
        ui->currencyCombo->addItem(QString::fromLatin1(code));
    for (const Store::Category &c : Store::categories())
        ui->categoryCombo->addItem(c.name, c.id);

    (tx.income ? ui->incomeRadio : ui->expenseRadio)->setChecked(true);
    if (tx.amount > 0)
        ui->amountEdit->setText(QString::number(double(tx.amount) / 100.0, 'f', 2));
    ui->currencyCombo->setCurrentText(tx.currency);
    ui->dateEdit->setDate(tx.date.isValid() ? tx.date : QDate::currentDate());
    const int cat = ui->categoryCombo->findData(tx.category);
    ui->categoryCombo->setCurrentIndex(cat >= 0 ? cat : 0);
    ui->payeeEdit->setText(tx.payee);
    ui->tagsEdit->setText(tx.tags);
    ui->noteEdit->setPlainText(tx.note);

    connect(ui->buttons, &QDialogButtonBox::accepted, this, &TransactionDialog::save);
}

TransactionDialog::~TransactionDialog()
{
    delete ui;
}

void TransactionDialog::save()
{
    const qint64 cents = Money::parse(ui->amountEdit->text());
    if (cents <= 0) {
        ui->errorLabel->setText(tr("Enter an amount, like 12.50."));
        ui->amountEdit->setFocus();
        return;
    }
    m_tx.income = ui->incomeRadio->isChecked();
    m_tx.amount = cents;
    m_tx.currency = ui->currencyCombo->currentText();
    m_tx.date = ui->dateEdit->date();
    m_tx.category = ui->categoryCombo->currentData().toInt();
    m_tx.payee = ui->payeeEdit->text().trimmed();
    m_tx.tags = ui->tagsEdit->text().trimmed();
    m_tx.note = ui->noteEdit->toPlainText().trimmed();
    accept();
}
