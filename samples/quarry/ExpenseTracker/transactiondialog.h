// Adds or edits one transaction (the form is transactiondialog.ui).
#pragma once

#include "store.h"

#include <QDialog>

namespace Ui { class TransactionDialog; }

class TransactionDialog : public QDialog
{
    Q_OBJECT
public:
    explicit TransactionDialog(const Store::Tx &tx, QWidget *parent = nullptr);
    ~TransactionDialog() override;

    Store::Tx transaction() const { return m_tx; }

private:
    void save();

    Ui::TransactionDialog *ui;
    Store::Tx m_tx;
};
