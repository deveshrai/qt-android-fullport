// The sheets for adding and editing: time, a client, a project, a new invoice.
#pragma once
#include "store.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

// Fills a combo box with the open projects ("Client · Project"), their ids as data.
void fillProjects(QComboBox *box, qint64 select = 0);

class EntryDialog : public QDialog
{
    Q_OBJECT
public:
    EntryDialog(const Entry &entry, QWidget *parent = nullptr);
    Entry entry() const;
    bool deleted() const { return m_deleted; }

private:
    void check();
    Entry m_entry;
    bool m_deleted = false;
    QComboBox *m_project;
    QDateEdit *m_day;
    QLineEdit *m_duration, *m_note;
    QCheckBox *m_billable;
    QLabel *m_hint;
    class QPushButton *m_ok;
};

class ClientDialog : public QDialog
{
    Q_OBJECT
public:
    ClientDialog(const Client &client, QWidget *parent = nullptr);
    Client client() const;

private:
    Client m_client;
    QLineEdit *m_name, *m_contact, *m_email, *m_rate, *m_tax;
    QPlainTextEdit *m_address;
    QComboBox *m_currency;
    QSpinBox *m_terms;
};

class ProjectDialog : public QDialog
{
    Q_OBJECT
public:
    ProjectDialog(const Project &project, QWidget *parent = nullptr);
    Project project() const;

private:
    Project m_project;
    QComboBox *m_client, *m_color;
    QLineEdit *m_name, *m_rate;
    QSpinBox *m_budget;
};

class NewInvoiceDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NewInvoiceDialog(QWidget *parent = nullptr);
    qint64 clientId() const;
    QDate from() const, to() const, issued() const;

private:
    void preview();
    QComboBox *m_client;
    QDateEdit *m_from, *m_to, *m_issued;
    QLabel *m_preview;
    class QPushButton *m_ok = nullptr;
};

void setupForm(class QFormLayout *form); // labels above fields when the dialog is narrow
