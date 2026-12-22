#include "store.h"

#include "money.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>

#include <cmath>

QString Invoice::statusText() const
{
    if (status == u"paid")
        return QCoreApplication::translate("Store", "Paid");
    if (overdue())
        return QCoreApplication::translate("Store", "Overdue");
    if (status == u"sent")
        return QCoreApplication::translate("Store", "Sent");
    return QCoreApplication::translate("Store", "Draft");
}


namespace Store {

const QStringList colors{QStringLiteral("#6366f1"), QStringLiteral("#0ea5e9"), QStringLiteral("#10b981"),
                         QStringLiteral("#f59e0b"), QStringLiteral("#ef4444"), QStringLiteral("#8b5cf6"),
                         QStringLiteral("#ec4899"), QStringLiteral("#14b8a6")};

static QString s_path;

// A null QString would bind as SQL NULL; the text columns are NOT NULL.
static QVariant text(const QString &s) { return s.isNull() ? QStringLiteral("") : s; }
static QVariant day(const QDate &d) { return d.isValid() ? d.toString(Qt::ISODate) : QStringLiteral(""); }

static QSqlQuery run(const QString &sql, const QVariantList &args = {})
{
    QSqlQuery q;
    q.prepare(sql);
    for (const QVariant &a : args)
        q.addBindValue(a);
    if (!q.exec())
        qWarning("SQL: %s (%s)", qPrintable(q.lastError().text()), qPrintable(sql));
    return q;
}

static qint64 scalar(const QString &sql, const QVariantList &args = {})
{
    QSqlQuery q = run(sql, args);
    return q.next() ? q.value(0).toLongLong() : 0;
}

QString path() { return s_path; }

QString open()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    s_path = dir + QStringLiteral("/time-invoices.db");
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    db.setDatabaseName(s_path);
    if (!db.open())
        return db.lastError().text();
    const char *schema[] = {
        "CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL)",
        "CREATE TABLE IF NOT EXISTS clients (id INTEGER PRIMARY KEY, name TEXT NOT NULL, contact TEXT NOT NULL DEFAULT '', email TEXT NOT NULL DEFAULT '', address TEXT NOT NULL DEFAULT '', currency TEXT NOT NULL DEFAULT 'USD', rate INTEGER NOT NULL DEFAULT 0, terms INTEGER NOT NULL DEFAULT 14, tax INTEGER NOT NULL DEFAULT 0, color TEXT NOT NULL DEFAULT '#6366f1', archived INTEGER NOT NULL DEFAULT 0)",
        "CREATE TABLE IF NOT EXISTS projects (id INTEGER PRIMARY KEY, client_id INTEGER NOT NULL REFERENCES clients(id), name TEXT NOT NULL, color TEXT NOT NULL DEFAULT '#6366f1', rate INTEGER, budget INTEGER NOT NULL DEFAULT 0, archived INTEGER NOT NULL DEFAULT 0)",
        "CREATE TABLE IF NOT EXISTS entries (id INTEGER PRIMARY KEY, project_id INTEGER NOT NULL REFERENCES projects(id), day TEXT NOT NULL, minutes INTEGER NOT NULL, note TEXT NOT NULL DEFAULT '', billable INTEGER NOT NULL DEFAULT 1, invoice_id INTEGER)",
        "CREATE INDEX IF NOT EXISTS entries_day ON entries(day)",
        "CREATE TABLE IF NOT EXISTS invoices (id INTEGER PRIMARY KEY, number TEXT NOT NULL, client_id INTEGER NOT NULL REFERENCES clients(id), issued TEXT NOT NULL, due TEXT NOT NULL, status TEXT NOT NULL DEFAULT 'draft', paid_on TEXT NOT NULL DEFAULT '', tax INTEGER NOT NULL DEFAULT 0, discount INTEGER NOT NULL DEFAULT 0, notes TEXT NOT NULL DEFAULT '', currency TEXT NOT NULL DEFAULT 'USD')",
        "CREATE TABLE IF NOT EXISTS lines (id INTEGER PRIMARY KEY, invoice_id INTEGER NOT NULL REFERENCES invoices(id), position INTEGER NOT NULL DEFAULT 0, description TEXT NOT NULL, qty REAL NOT NULL DEFAULT 1, price INTEGER NOT NULL DEFAULT 0)",
    };
    for (const char *sql : schema)
        run(QString::fromLatin1(sql));
    if (setting(QStringLiteral("initialised")).isEmpty()) {
        setSetting(QStringLiteral("initialised"), QStringLiteral("1"));
        loadSample(QDate::currentDate());
    }
    return {};
}

QString setting(const QString &key, const QString &fallback)
{
    QSqlQuery q = run(QStringLiteral("SELECT value FROM settings WHERE key = ?"), {key});
    return q.next() ? q.value(0).toString() : fallback;
}

void setSetting(const QString &key, const QString &value)
{
    run(QStringLiteral("INSERT INTO settings (key, value) VALUES (?, ?) ON CONFLICT(key) DO UPDATE SET value = excluded.value"),
        {key, text(value)});
}

int intSetting(const QString &key, int fallback)
{
    bool ok = false;
    const int v = setting(key).toInt(&ok);
    return ok ? v : fallback;
}

// --- Clients and projects ---

static Client readClient(const QSqlQuery &q)
{
    Client c;
    c.id = q.value(0).toLongLong();
    c.name = q.value(1).toString();
    c.contact = q.value(2).toString();
    c.email = q.value(3).toString();
    c.address = q.value(4).toString();
    c.currency = q.value(5).toString();
    c.rate = q.value(6).toLongLong();
    c.terms = q.value(7).toInt();
    c.tax = q.value(8).toInt();
    c.color = q.value(9).toString();
    c.archived = q.value(10).toBool();
    return c;
}
static const char clientCols[] = "id, name, contact, email, address, currency, rate, terms, tax, color, archived";

QList<Client> clients(bool withArchived)
{
    QList<Client> out;
    QSqlQuery q = run(QStringLiteral("SELECT %1 FROM clients %2 ORDER BY name COLLATE NOCASE")
                          .arg(QLatin1String(clientCols), withArchived ? QString() : QStringLiteral("WHERE archived = 0")));
    while (q.next())
        out << readClient(q);
    return out;
}

Client client(qint64 id)
{
    QSqlQuery q = run(QStringLiteral("SELECT %1 FROM clients WHERE id = ?").arg(QLatin1String(clientCols)), {id});
    return q.next() ? readClient(q) : Client{};
}

qint64 saveClient(const Client &c)
{
    const QVariantList v{text(c.name), text(c.contact), text(c.email), text(c.address), text(c.currency),
                         c.rate, c.terms, c.tax, text(c.color), int(c.archived)};
    if (c.id) {
        run(QStringLiteral("UPDATE clients SET name=?, contact=?, email=?, address=?, currency=?, rate=?, terms=?, tax=?, color=?, archived=? WHERE id=?"),
            v + QVariantList{c.id});
        return c.id;
    }
    return run(QStringLiteral("INSERT INTO clients (name, contact, email, address, currency, rate, terms, tax, color, archived) VALUES (?,?,?,?,?,?,?,?,?,?)"), v)
        .lastInsertId().toLongLong();
}

bool removeClient(qint64 id)
{
    if (scalar(QStringLiteral("SELECT COUNT(*) FROM invoices WHERE client_id = ?"), {id})) {
        run(QStringLiteral("UPDATE clients SET archived = 1 WHERE id = ?"), {id});
        run(QStringLiteral("UPDATE projects SET archived = 1 WHERE client_id = ?"), {id});
        return false;
    }
    run(QStringLiteral("DELETE FROM entries WHERE project_id IN (SELECT id FROM projects WHERE client_id = ?)"), {id});
    run(QStringLiteral("DELETE FROM projects WHERE client_id = ?"), {id});
    run(QStringLiteral("DELETE FROM clients WHERE id = ?"), {id});
    return true;
}

static Project readProject(const QSqlQuery &q)
{
    Project p;
    p.id = q.value(0).toLongLong();
    p.clientId = q.value(1).toLongLong();
    p.name = q.value(2).toString();
    p.color = q.value(3).toString();
    p.rate = q.value(4).isNull() ? -1 : q.value(4).toLongLong();
    p.budget = q.value(5).toInt();
    p.archived = q.value(6).toBool();
    return p;
}

QList<Project> projects(qint64 clientId, bool withArchived)
{
    QStringList where;
    QVariantList args;
    if (clientId) {
        where << QStringLiteral("p.client_id = ?");
        args << clientId;
    }
    if (!withArchived)
        where << QStringLiteral("p.archived = 0");
    QList<Project> out;
    QSqlQuery q = run(QStringLiteral("SELECT p.id, p.client_id, p.name, p.color, p.rate, p.budget, p.archived FROM projects p "
                                     "JOIN clients c ON c.id = p.client_id %1 ORDER BY c.name COLLATE NOCASE, p.name COLLATE NOCASE")
                          .arg(where.isEmpty() ? QString() : QStringLiteral("WHERE ") + where.join(QStringLiteral(" AND "))),
                      args);
    while (q.next())
        out << readProject(q);
    return out;
}

Project project(qint64 id)
{
    QSqlQuery q = run(QStringLiteral("SELECT id, client_id, name, color, rate, budget, archived FROM projects WHERE id = ?"), {id});
    return q.next() ? readProject(q) : Project{};
}

qint64 saveProject(const Project &p)
{
    const QVariantList v{p.clientId, text(p.name), text(p.color), p.rate < 0 ? QVariant(QMetaType::fromType<qint64>()) : QVariant(p.rate),
                         p.budget, int(p.archived)};
    if (p.id) {
        run(QStringLiteral("UPDATE projects SET client_id=?, name=?, color=?, rate=?, budget=?, archived=? WHERE id=?"), v + QVariantList{p.id});
        return p.id;
    }
    return run(QStringLiteral("INSERT INTO projects (client_id, name, color, rate, budget, archived) VALUES (?,?,?,?,?,?)"), v)
        .lastInsertId().toLongLong();
}

bool removeProject(qint64 id)
{
    if (scalar(QStringLiteral("SELECT COUNT(*) FROM entries WHERE project_id = ? AND invoice_id IS NOT NULL"), {id})) {
        run(QStringLiteral("UPDATE projects SET archived = 1 WHERE id = ?"), {id});
        return false;
    }
    run(QStringLiteral("DELETE FROM entries WHERE project_id = ?"), {id});
    run(QStringLiteral("DELETE FROM projects WHERE id = ?"), {id});
    return true;
}

qint64 rateOf(const Project &p)
{
    return p.rate >= 0 ? p.rate : client(p.clientId).rate;
}

int minutesOn(qint64 projectId)
{
    return int(scalar(QStringLiteral("SELECT COALESCE(SUM(minutes), 0) FROM entries WHERE project_id = ?"), {projectId}));
}

// --- Time ---

QList<Entry> entries(const QDate &from, const QDate &to)
{
    QList<Entry> out;
    QSqlQuery q = run(QStringLiteral("SELECT id, project_id, day, minutes, note, billable, invoice_id FROM entries "
                                     "WHERE day BETWEEN ? AND ? ORDER BY day DESC, id DESC"),
                      {day(from), day(to)});
    while (q.next()) {
        Entry e;
        e.id = q.value(0).toLongLong();
        e.projectId = q.value(1).toLongLong();
        e.day = QDate::fromString(q.value(2).toString(), Qt::ISODate);
        e.minutes = q.value(3).toInt();
        e.note = q.value(4).toString();
        e.billable = q.value(5).toBool();
        e.invoiceId = q.value(6).toLongLong();
        out << e;
    }
    return out;
}

qint64 saveEntry(const Entry &e)
{
    const QVariantList v{e.projectId, day(e.day), e.minutes, text(e.note), int(e.billable)};
    if (e.id) {
        run(QStringLiteral("UPDATE entries SET project_id=?, day=?, minutes=?, note=?, billable=? WHERE id=?"), v + QVariantList{e.id});
        return e.id;
    }
    return run(QStringLiteral("INSERT INTO entries (project_id, day, minutes, note, billable) VALUES (?,?,?,?,?)"), v)
        .lastInsertId().toLongLong();
}

void removeEntry(qint64 id) { run(QStringLiteral("DELETE FROM entries WHERE id = ?"), {id}); }

// --- Invoices ---

static Invoice readInvoice(const QSqlQuery &q)
{
    Invoice i;
    i.id = q.value(0).toLongLong();
    i.number = q.value(1).toString();
    i.clientId = q.value(2).toLongLong();
    i.issued = QDate::fromString(q.value(3).toString(), Qt::ISODate);
    i.due = QDate::fromString(q.value(4).toString(), Qt::ISODate);
    i.status = q.value(5).toString();
    i.paidOn = QDate::fromString(q.value(6).toString(), Qt::ISODate);
    i.tax = q.value(7).toInt();
    i.discount = q.value(8).toInt();
    i.notes = q.value(9).toString();
    i.currency = q.value(10).toString();
    return i;
}
static const char invoiceCols[] = "id, number, client_id, issued, due, status, paid_on, tax, discount, notes, currency";

QList<Invoice> invoices()
{
    QList<Invoice> out;
    QSqlQuery q = run(QStringLiteral("SELECT %1 FROM invoices ORDER BY issued DESC, id DESC").arg(QLatin1String(invoiceCols)));
    while (q.next())
        out << readInvoice(q);
    return out;
}

Invoice invoice(qint64 id)
{
    QSqlQuery q = run(QStringLiteral("SELECT %1 FROM invoices WHERE id = ?").arg(QLatin1String(invoiceCols)), {id});
    return q.next() ? readInvoice(q) : Invoice{};
}

QList<Line> lines(qint64 invoiceId)
{
    QList<Line> out;
    QSqlQuery q = run(QStringLiteral("SELECT id, description, qty, price FROM lines WHERE invoice_id = ? ORDER BY position, id"), {invoiceId});
    while (q.next()) {
        Line l;
        l.id = q.value(0).toLongLong();
        l.description = q.value(1).toString();
        l.qty = q.value(2).toDouble();
        l.price = q.value(3).toLongLong();
        out << l;
    }
    return out;
}

void saveInvoice(const Invoice &inv, const QList<Line> &ls)
{
    QSqlDatabase::database().transaction();
    run(QStringLiteral("UPDATE invoices SET number=?, issued=?, due=?, tax=?, discount=?, notes=? WHERE id=?"),
        {text(inv.number), day(inv.issued), day(inv.due), inv.tax, inv.discount, text(inv.notes), inv.id});
    run(QStringLiteral("DELETE FROM lines WHERE invoice_id = ?"), {inv.id});
    int pos = 0;
    for (const Line &l : ls)
        run(QStringLiteral("INSERT INTO lines (invoice_id, position, description, qty, price) VALUES (?,?,?,?,?)"),
            {inv.id, pos++, text(l.description), l.qty, l.price});
    QSqlDatabase::database().commit();
}

Totals totals(const Invoice &inv, const QList<Line> &ls)
{
    Totals t;
    for (const Line &l : ls)
        t.subtotal += l.amount();
    t.discount = (t.subtotal * inv.discount + 5000) / 10000;
    t.tax = ((t.subtotal - t.discount) * inv.tax + 5000) / 10000;
    t.total = t.subtotal - t.discount + t.tax;
    return t;
}

Totals totals(qint64 invoiceId) { return totals(invoice(invoiceId), lines(invoiceId)); }

static QString nextNumber(const QDate &issued)
{
    const int n = intSetting(QStringLiteral("next_number"), 1);
    setSetting(QStringLiteral("next_number"), QString::number(n + 1));
    QString format = setting(QStringLiteral("number_format"), QStringLiteral("INV-{year}-{n}"));
    return format.replace(QStringLiteral("{year}"), QString::number(issued.year()))
        .replace(QStringLiteral("{n}"), QStringLiteral("%1").arg(n, 3, 10, QLatin1Char('0')));
}

qint64 createInvoice(const Client &c, const QDate &from, const QDate &to, const QDate &issued)
{
    QSqlQuery q = run(QStringLiteral("SELECT e.project_id, SUM(e.minutes) FROM entries e JOIN projects p ON p.id = e.project_id "
                                     "WHERE p.client_id = ? AND e.billable = 1 AND e.invoice_id IS NULL AND e.day BETWEEN ? AND ? "
                                     "GROUP BY e.project_id ORDER BY MIN(e.day)"),
                      {c.id, day(from), day(to)});
    QList<Line> ls;
    while (q.next()) {
        const Project p = project(q.value(0).toLongLong());
        Line l;
        l.description = QCoreApplication::translate("Store", "%1, %2 to %3")
                            .arg(p.name, QLocale(QLocale::English).toString(from, QStringLiteral("d MMM")),
                                 QLocale(QLocale::English).toString(to, QStringLiteral("d MMM yyyy")));
        l.qty = std::round(q.value(1).toDouble() / 60.0 * 100) / 100;
        l.price = rateOf(p);
        ls << l;
    }
    if (ls.isEmpty())
        return 0;
    const qint64 id = run(QStringLiteral("INSERT INTO invoices (number, client_id, issued, due, tax, currency, notes) VALUES (?,?,?,?,?,?,?)"),
                          {nextNumber(issued), c.id, day(issued), day(issued.addDays(c.terms)), c.tax, text(c.currency),
                           text(setting(QStringLiteral("default_notes"), QStringLiteral("Thank you for your business.")))})
                          .lastInsertId().toLongLong();
    Invoice inv = invoice(id);
    saveInvoice(inv, ls);
    run(QStringLiteral("UPDATE entries SET invoice_id = ? WHERE invoice_id IS NULL AND billable = 1 AND day BETWEEN ? AND ? "
                       "AND project_id IN (SELECT id FROM projects WHERE client_id = ?)"),
        {id, day(from), day(to), c.id});
    return id;
}

void setStatus(qint64 invoiceId, const QString &status, const QDate &paidOn)
{
    run(QStringLiteral("UPDATE invoices SET status = ?, paid_on = ? WHERE id = ?"),
        {status, day(status == u"paid" ? (paidOn.isValid() ? paidOn : QDate::currentDate()) : QDate()), invoiceId});
}

void removeInvoice(qint64 invoiceId)
{
    run(QStringLiteral("UPDATE entries SET invoice_id = NULL WHERE invoice_id = ?"), {invoiceId});
    run(QStringLiteral("DELETE FROM lines WHERE invoice_id = ?"), {invoiceId});
    run(QStringLiteral("DELETE FROM invoices WHERE id = ?"), {invoiceId});
}

// --- The dashboard ---

int minutesBetween(const QDate &from, const QDate &to)
{
    return int(scalar(QStringLiteral("SELECT COALESCE(SUM(minutes), 0) FROM entries WHERE day BETWEEN ? AND ?"), {day(from), day(to)}));
}

QMap<QString, qint64> unbilled()
{
    QMap<QString, qint64> out;
    QSqlQuery q = run(QStringLiteral("SELECT e.minutes, p.rate, c.rate, c.currency FROM entries e JOIN projects p ON p.id = e.project_id "
                                     "JOIN clients c ON c.id = p.client_id WHERE e.billable = 1 AND e.invoice_id IS NULL"));
    while (q.next()) {
        const qint64 rate = q.value(1).isNull() ? q.value(2).toLongLong() : q.value(1).toLongLong();
        out[q.value(3).toString()] += q.value(0).toLongLong() * rate / 60;
    }
    return out;
}

QMap<QString, qint64> outstanding(int *overdueCount)
{
    QMap<QString, qint64> out;
    int overdue = 0;
    for (const Invoice &i : invoices()) {
        if (i.status != u"sent")
            continue;
        out[i.currency] += totals(i.id).total;
        overdue += i.overdue();
    }
    if (overdueCount)
        *overdueCount = overdue;
    return out;
}

QMap<QString, qint64> paidSince(const QDate &from)
{
    QMap<QString, qint64> out;
    for (const Invoice &i : invoices())
        if (i.status == u"paid" && i.paidOn >= from)
            out[i.currency] += totals(i.id).total;
    return out;
}

QList<QPair<QDate, qint64>> paidByMonth(const QString &currency, int months)
{
    const QDate first = QDate::currentDate().addMonths(-(months - 1));
    QList<QPair<QDate, qint64>> out;
    for (int m = 0; m < months; ++m)
        out.append({QDate(first.year(), first.month(), 1).addMonths(m), 0});
    for (const Invoice &i : invoices()) {
        if (i.status != u"paid" || i.currency != currency)
            continue;
        for (auto &slot : out)
            if (slot.first.year() == i.paidOn.year() && slot.first.month() == i.paidOn.month())
                slot.second += totals(i.id).total;
    }
    return out;
}

// --- Files ---

static QString csv(QString s)
{
    if (s.contains(QLatin1Char(',')) || s.contains(QLatin1Char('"')) || s.contains(QLatin1Char('\n')))
        s = QLatin1Char('"') + s.replace(QLatin1Char('"'), QStringLiteral("\"\"")) + QLatin1Char('"');
    return s;
}

QString exportTimeCsv()
{
    QString out = QStringLiteral("date,client,project,hours,note,billable,invoice\n");
    QSqlQuery q = run(QStringLiteral("SELECT e.day, c.name, p.name, e.minutes, e.note, e.billable, COALESCE(i.number, '') FROM entries e "
                                     "JOIN projects p ON p.id = e.project_id JOIN clients c ON c.id = p.client_id "
                                     "LEFT JOIN invoices i ON i.id = e.invoice_id ORDER BY e.day, e.id"));
    while (q.next())
        out += QStringList{q.value(0).toString(), csv(q.value(1).toString()), csv(q.value(2).toString()),
                           QString::number(q.value(3).toInt() / 60.0, 'f', 2), csv(q.value(4).toString()),
                           q.value(5).toBool() ? QStringLiteral("yes") : QStringLiteral("no"), csv(q.value(6).toString())}
                   .join(QLatin1Char(',')) + QLatin1Char('\n');
    return out;
}

QString exportInvoicesCsv()
{
    QString out = QStringLiteral("number,client,issued,due,status,paid_on,currency,subtotal,discount,tax,total\n");
    for (const Invoice &i : invoices()) {
        const Totals t = totals(i.id);
        auto amount = [](qint64 c) { return QString::number(c / 100.0, 'f', 2); };
        out += QStringList{csv(i.number), csv(client(i.clientId).name), i.issued.toString(Qt::ISODate), i.due.toString(Qt::ISODate),
                           i.status, i.paidOn.toString(Qt::ISODate), i.currency, amount(t.subtotal), amount(t.discount),
                           amount(t.tax), amount(t.total)}
                   .join(QLatin1Char(',')) + QLatin1Char('\n');
    }
    return out;
}

QString backup(const QString &file)
{
    // A consistent copy of the open database, then its bytes to the chosen place (which may be
    // a content: URI on Android).
    const QString temp = QDir::tempPath() + QStringLiteral("/time-invoices-backup.db");
    QFile::remove(temp);
    QSqlQuery q;
    if (!q.exec(QStringLiteral("VACUUM INTO '%1'").arg(QString(temp).replace(QLatin1Char('\''), QStringLiteral("''")))))
        return q.lastError().text();
    QFile in(temp), out(file);
    if (!in.open(QIODevice::ReadOnly) || !out.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return out.errorString();
    out.write(in.readAll());
    in.close();
    QFile::remove(temp);
    return {};
}

void deleteAll()
{
    for (const char *t : {"lines", "invoices", "entries", "projects", "clients"})
        run(QStringLiteral("DELETE FROM %1").arg(QLatin1String(t)));
    run(QStringLiteral("DELETE FROM settings WHERE key LIKE 'timer_%' OR key = 'next_number'"));
}

} // namespace Store
