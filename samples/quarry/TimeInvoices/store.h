// The data, in SQLite in the app's data folder: clients, projects, time entries, invoices
// and their lines, and settings. Every function works on the one open database.
#pragma once
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>

struct Client {
    qint64 id = 0;
    QString name, contact, email, address, currency = QStringLiteral("USD");
    qint64 rate = 0;  // cents an hour
    int terms = 14;   // days to pay
    int tax = 0;      // basis points
    QString color = QStringLiteral("#6366f1");
    bool archived = false;
};

struct Project {
    qint64 id = 0, clientId = 0;
    QString name, color = QStringLiteral("#6366f1");
    qint64 rate = -1; // cents an hour; -1: the client's
    int budget = 0;   // minutes; 0: none
    bool archived = false;
};

struct Entry {
    qint64 id = 0, projectId = 0;
    QDate day;
    int minutes = 0;
    QString note;
    bool billable = true;
    qint64 invoiceId = 0; // 0: not invoiced
};

struct Invoice {
    qint64 id = 0;
    QString number;
    qint64 clientId = 0;
    QDate issued, due;
    QString status = QStringLiteral("draft"); // draft, sent, paid
    QDate paidOn;
    int tax = 0, discount = 0; // basis points
    QString notes, currency = QStringLiteral("USD");
    bool overdue() const { return status == u"sent" && due < QDate::currentDate(); }
    QString statusText() const;
};

struct Line {
    qint64 id = 0;
    QString description;
    double qty = 1;
    qint64 price = 0; // cents
    qint64 amount() const { return qint64(qty * double(price) + (qty * double(price) >= 0 ? 0.5 : -0.5)); }
};

struct Totals {
    qint64 subtotal = 0, discount = 0, tax = 0, total = 0;
};

namespace Store {
QString open();          // "" or what went wrong
QString path();

QString setting(const QString &key, const QString &fallback = {});
void setSetting(const QString &key, const QString &value);
int intSetting(const QString &key, int fallback);

QList<Client> clients(bool withArchived = false);
Client client(qint64 id);
qint64 saveClient(const Client &c);
bool removeClient(qint64 id); // archived instead when it has invoices; true when deleted

QList<Project> projects(qint64 clientId = 0, bool withArchived = false);
Project project(qint64 id);
qint64 saveProject(const Project &p);
bool removeProject(qint64 id);
qint64 rateOf(const Project &p);
int minutesOn(qint64 projectId); // all time logged

QList<Entry> entries(const QDate &from, const QDate &to);
qint64 saveEntry(const Entry &e);
void removeEntry(qint64 id);

QList<Invoice> invoices();
Invoice invoice(qint64 id);
QList<Line> lines(qint64 invoiceId);
void saveInvoice(const Invoice &inv, const QList<Line> &lines);
Totals totals(const Invoice &inv, const QList<Line> &lines);
Totals totals(qint64 invoiceId);
// A draft from the client's unbilled time between the dates: a line per project at its rate.
// 0 when there's nothing to bill.
qint64 createInvoice(const Client &c, const QDate &from, const QDate &to, const QDate &issued);
void setStatus(qint64 invoiceId, const QString &status, const QDate &paidOn = {});
void removeInvoice(qint64 invoiceId); // frees its time

// The dashboard.
int minutesBetween(const QDate &from, const QDate &to);
QMap<QString, qint64> unbilled();             // currency → amount
QMap<QString, qint64> outstanding(int *overdueCount = nullptr);
QMap<QString, qint64> paidSince(const QDate &from);
QList<QPair<QDate, qint64>> paidByMonth(const QString &currency, int months);

QString exportTimeCsv();
QString exportInvoicesCsv();
QString backup(const QString &file); // "" or what went wrong
void deleteAll();
void loadSample(const QDate &today);

extern const QStringList colors;
}
