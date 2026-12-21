#include "store.h"

#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTextStream>
#include <QVariant>

namespace Store {

static const char *const kSchema[] = {
    "CREATE TABLE IF NOT EXISTS categories (id INTEGER PRIMARY KEY, name TEXT NOT NULL UNIQUE, "
    "color TEXT NOT NULL, budget INTEGER NOT NULL DEFAULT 0)",
    "CREATE TABLE IF NOT EXISTS transactions (id INTEGER PRIMARY KEY, date TEXT NOT NULL, "
    "kind TEXT NOT NULL, amount INTEGER NOT NULL, currency TEXT NOT NULL, "
    "amount_base INTEGER NOT NULL, category_id INTEGER NOT NULL, payee TEXT NOT NULL DEFAULT '', "
    "tags TEXT NOT NULL DEFAULT '', note TEXT NOT NULL DEFAULT '', rule_id INTEGER)",
    "CREATE INDEX IF NOT EXISTS tx_date ON transactions (date)",
    "CREATE TABLE IF NOT EXISTS rules (id INTEGER PRIMARY KEY, kind TEXT NOT NULL, "
    "amount INTEGER NOT NULL, currency TEXT NOT NULL, category_id INTEGER NOT NULL, "
    "payee TEXT NOT NULL DEFAULT '', tags TEXT NOT NULL DEFAULT '', next_date TEXT NOT NULL, "
    "active INTEGER NOT NULL DEFAULT 1)",
    "CREATE TABLE IF NOT EXISTS rates (code TEXT PRIMARY KEY, rate REAL NOT NULL)",
    "CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL)",
};

static const struct { const char *name; const char *color; } kDefaultCategories[] = {
    {"Housing", "#6366f1"},   {"Groceries", "#10b981"}, {"Dining", "#f59e0b"},
    {"Transport", "#0ea5e9"}, {"Utilities", "#8b5cf6"}, {"Fun", "#ec4899"},
    {"Health", "#14b8a6"},    {"Shopping", "#ef4444"},  {"Salary", "#22c55e"},
    {"Other", "#94a3b8"},
};

// Qt binds a null QString as SQL NULL; the text columns are NOT NULL.
static QString text(const QString &s) { return s.isNull() ? QStringLiteral("") : s; }

static QString iso(const QDate &d) { return d.toString(Qt::ISODate); }
static QDate monthStart(const QDate &d) { return QDate(d.year(), d.month(), 1); }
static QDate monthEnd(const QDate &d) { return monthStart(d).addMonths(1).addDays(-1); }

static QSqlQuery run(const QString &sql, const QVariantList &args = {})
{
    QSqlQuery q;
    q.prepare(sql);
    for (const QVariant &a : args)
        q.addBindValue(a);
    if (!q.exec())
        qWarning("SQL error: %s in %s", qPrintable(q.lastError().text()), qPrintable(sql));
    return q;
}

static qint64 scalar(const QString &sql, const QVariantList &args = {})
{
    QSqlQuery q = run(sql, args);
    return q.next() ? q.value(0).toLongLong() : 0;
}

static void createSchema()
{
    for (const char *sql : kSchema)
        run(QString::fromLatin1(sql));
    for (const auto &c : kDefaultCategories)
        run("INSERT OR IGNORE INTO categories (name, color) VALUES (?, ?)",
            {QString::fromLatin1(c.name), QString::fromLatin1(c.color)});
}

QString open()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    db.setDatabaseName(dir + QStringLiteral("/expenses.db"));
    if (!db.open())
        return db.lastError().text();
    createSchema();
    if (scalar("SELECT COUNT(*) FROM settings WHERE key = 'initialised'") == 0) {
        loadSample(QDate::currentDate());
        run("INSERT INTO settings VALUES ('initialised', '1')");
    }
    return {};
}

QList<Category> categories()
{
    QList<Category> list;
    QSqlQuery q = run("SELECT id, name, color, budget FROM categories ORDER BY id");
    while (q.next())
        list.append({q.value(0).toInt(), q.value(1).toString(), QColor(q.value(2).toString()),
                     q.value(3).toLongLong()});
    return list;
}

Category category(int id)
{
    for (const Category &c : categories())
        if (c.id == id)
            return c;
    return {};
}

static int categoryNamed(const QString &name)
{
    return int(scalar("SELECT id FROM categories WHERE name = ?", {name}));
}

void setBudget(int categoryId, qint64 cents)
{
    run("UPDATE categories SET budget = ? WHERE id = ?", {cents, categoryId});
}

double rate(const QString &currency)
{
    if (currency == QLatin1String("USD"))
        return 1.0;
    QSqlQuery q = run("SELECT rate FROM rates WHERE code = ?", {currency});
    return q.next() ? q.value(0).toDouble() : 1.0;
}

qint64 toBase(qint64 cents, const QString &currency)
{
    return qRound64(double(cents) * rate(currency));
}

static int saveTxRule(const Tx &t, int ruleId)
{
    const QVariantList values = {iso(t.date), t.income ? "income" : "expense", t.amount,
                                 t.currency, toBase(t.amount, t.currency), t.category,
                                 text(t.payee), text(t.tags), text(t.note)};
    if (t.id == 0) {
        QVariantList args = values;
        args.append(ruleId ? QVariant(ruleId) : QVariant());
        QSqlQuery q = run("INSERT INTO transactions (date, kind, amount, currency, amount_base, "
                          "category_id, payee, tags, note, rule_id) VALUES (?,?,?,?,?,?,?,?,?,?)",
                          args);
        return q.lastInsertId().toInt();
    }
    QVariantList args = values;
    args.append(t.id);
    run("UPDATE transactions SET date=?, kind=?, amount=?, currency=?, amount_base=?, "
        "category_id=?, payee=?, tags=?, note=? WHERE id=?",
        args);
    return t.id;
}

int saveTx(const Tx &t)
{
    return saveTxRule(t, 0);
}

Tx tx(int id)
{
    QSqlQuery q = run("SELECT date, kind, amount, currency, category_id, payee, tags, note "
                      "FROM transactions WHERE id = ?",
                      {id});
    Tx t;
    if (!q.next())
        return t;
    t.id = id;
    t.date = QDate::fromString(q.value(0).toString(), Qt::ISODate);
    t.income = q.value(1).toString() == QLatin1String("income");
    t.amount = q.value(2).toLongLong();
    t.currency = q.value(3).toString();
    t.category = q.value(4).toInt();
    t.payee = q.value(5).toString();
    t.tags = q.value(6).toString();
    t.note = q.value(7).toString();
    return t;
}

void deleteTx(int id)
{
    run("DELETE FROM transactions WHERE id = ?", {id});
}

static int saveRule(const Rule &r)
{
    QSqlQuery q = run("INSERT INTO rules (kind, amount, currency, category_id, payee, tags, "
                      "next_date, active) VALUES (?,?,?,?,?,?,?,?)",
                      {r.income ? "income" : "expense", r.amount, r.currency, r.category,
                       text(r.payee), text(r.tags), iso(r.next), r.active ? 1 : 0});
    return q.lastInsertId().toInt();
}

QList<Rule> rules()
{
    QList<Rule> list;
    QSqlQuery q = run("SELECT id, kind, amount, currency, category_id, payee, tags, next_date, "
                      "active FROM rules ORDER BY next_date");
    while (q.next()) {
        Rule r;
        r.id = q.value(0).toInt();
        r.income = q.value(1).toString() == QLatin1String("income");
        r.amount = q.value(2).toLongLong();
        r.currency = q.value(3).toString();
        r.category = q.value(4).toInt();
        r.payee = q.value(5).toString();
        r.tags = q.value(6).toString();
        r.next = QDate::fromString(q.value(7).toString(), Qt::ISODate);
        r.active = q.value(8).toBool();
        list.append(r);
    }
    return list;
}

void setRuleActive(int id, bool active)
{
    run("UPDATE rules SET active = ? WHERE id = ?", {active ? 1 : 0, id});
}

void deleteRule(int id)
{
    run("DELETE FROM rules WHERE id = ?", {id});
}

int postDueRules(const QDate &today)
{
    int posted = 0;
    for (Rule r : rules()) {
        if (!r.active)
            continue;
        while (r.next.isValid() && r.next <= today) {
            Tx t;
            t.date = r.next;
            t.income = r.income;
            t.amount = r.amount;
            t.currency = r.currency;
            t.category = r.category;
            t.payee = r.payee;
            t.tags = r.tags;
            saveTxRule(t, r.id);
            ++posted;
            r.next = r.next.addMonths(1);
        }
        run("UPDATE rules SET next_date = ? WHERE id = ?", {iso(r.next), r.id});
    }
    return posted;
}

qint64 income(const QDate &month)
{
    return scalar("SELECT COALESCE(SUM(amount_base), 0) FROM transactions WHERE kind = 'income' "
                  "AND date BETWEEN ? AND ?",
                  {iso(monthStart(month)), iso(monthEnd(month))});
}

qint64 spending(const QDate &month)
{
    return scalar("SELECT COALESCE(SUM(amount_base), 0) FROM transactions WHERE kind = 'expense' "
                  "AND date BETWEEN ? AND ?",
                  {iso(monthStart(month)), iso(monthEnd(month))});
}

QList<CategoryTotal> spendingByCategory(const QDate &month)
{
    QList<CategoryTotal> list;
    QSqlQuery q = run("SELECT category_id, SUM(amount_base) AS s FROM transactions "
                      "WHERE kind = 'expense' AND date BETWEEN ? AND ? "
                      "GROUP BY category_id ORDER BY s DESC",
                      {iso(monthStart(month)), iso(monthEnd(month))});
    while (q.next())
        list.append({category(q.value(0).toInt()), q.value(1).toLongLong()});
    return list;
}

qint64 averageSpending(int categoryId, const QDate &month, int monthsBefore)
{
    const QDate from = monthStart(month).addMonths(-monthsBefore);
    const QDate to = monthStart(month).addDays(-1);
    const qint64 sum = scalar("SELECT COALESCE(SUM(amount_base), 0) FROM transactions "
                              "WHERE kind = 'expense' AND category_id = ? AND date BETWEEN ? AND ?",
                              {categoryId, iso(from), iso(to)});
    return monthsBefore > 0 ? sum / monthsBefore : 0;
}

qint64 dueRuleSpending(int categoryId, const QDate &from, const QDate &to)
{
    qint64 sum = 0;
    for (const Rule &r : rules()) {
        if (r.active && !r.income && r.category == categoryId && r.next >= from && r.next <= to)
            sum += toBase(r.amount, r.currency);
    }
    return sum;
}

void deleteAll()
{
    run("DELETE FROM transactions");
    run("DELETE FROM rules");
    run("UPDATE categories SET budget = 0");
}

QString exportCsv(const QDate &month, const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return f.errorString();
    QTextStream out(&f);
    out << "date,type,amount,currency,category,payee,tags,note\n";
    QSqlQuery q = run("SELECT t.date, t.kind, t.amount, t.currency, c.name, t.payee, t.tags, t.note "
                      "FROM transactions t JOIN categories c ON c.id = t.category_id "
                      "WHERE t.date BETWEEN ? AND ? ORDER BY t.date",
                      {iso(monthStart(month)), iso(monthEnd(month))});
    auto quote = [](QString s) {
        if (s.contains(QLatin1Char(',')) || s.contains(QLatin1Char('"'))) {
            s.replace(QLatin1String("\""), QLatin1String("\"\""));
            s = QLatin1Char('"') + s + QLatin1Char('"');
        }
        return s;
    };
    while (q.next()) {
        const qint64 cents = q.value(2).toLongLong();
        out << q.value(0).toString() << ',' << q.value(1).toString() << ','
            << QString::number(cents / 100) << '.'
            << QStringLiteral("%1").arg(cents % 100, 2, 10, QLatin1Char('0')) << ','
            << q.value(3).toString() << ',' << quote(q.value(4).toString()) << ','
            << quote(q.value(5).toString()) << ',' << quote(q.value(6).toString()) << ','
            << quote(q.value(7).toString()) << '\n';
    }
    return {};
}

// ---- sample data: a believable year ending this month, the same every time ----

namespace {
struct Rng
{
    quint64 s;
    quint64 next()
    {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return s >> 33;
    }
    qint64 range(qint64 lo, qint64 hi) { return lo + qint64(next() % quint64(hi - lo + 1)); }
    template<size_t N> const char *pick(const char *const (&items)[N]) { return items[next() % N]; }
};
} // namespace

int loadSample(const QDate &today)
{
    QSqlDatabase::database().transaction();
    Rng rng{42};
    const int housing = categoryNamed("Housing"), groceries = categoryNamed("Groceries"),
              dining = categoryNamed("Dining"), transport = categoryNamed("Transport"),
              utilities = categoryNamed("Utilities"), fun = categoryNamed("Fun"),
              health = categoryNamed("Health"), shopping = categoryNamed("Shopping"),
              salary = categoryNamed("Salary");
    run("INSERT OR REPLACE INTO rates VALUES ('EUR', 1.08)");
    run("INSERT OR REPLACE INTO rates VALUES ('GBP', 1.27)");
    int n = 0;
    auto add = [&](const QDate &date, bool income, qint64 cents, const char *cur, int cat,
                   const QString &payee, const char *tags, int rule) {
        if (date > today)
            return;
        Tx t;
        t.date = date;
        t.income = income;
        t.amount = cents;
        t.currency = QString::fromLatin1(cur);
        t.category = cat;
        t.payee = payee;
        t.tags = QString::fromLatin1(tags);
        saveTxRule(t, rule);
        ++n;
    };
    const QDate first = monthStart(today);
    const QDate start = first.addMonths(-11);
    auto nextOf = [&](int day) {
        const QDate thisMonth(today.year(), today.month(), qMin(day, 28));
        return thisMonth > today ? thisMonth : thisMonth.addMonths(1);
    };
    auto rule = [&](const char *payee, bool income, qint64 cents, int cat, const char *tags,
                    const QDate &next, bool active) {
        Rule r;
        r.income = income;
        r.amount = cents;
        r.category = cat;
        r.payee = QString::fromLatin1(payee);
        r.tags = QString::fromLatin1(tags);
        r.next = next;
        r.active = active;
        return saveRule(r);
    };
    const int rent = rule("Rent", false, 145000, housing, "home", nextOf(1), true);
    const int pay = rule("Acme Corp", true, 520000, salary, "work", nextOf(28), true);
    const int gym = rule("Peak Fitness", false, 3900, health, "gym", nextOf(5), true);
    const int stream = rule("StreamFlix", false, 1549, fun, "subscription", nextOf(12), true);
    rule("Car insurance", false, 9800, transport, "car", nextOf(20), false);

    int k = 0;
    for (QDate month = start; month <= today; month = month.addMonths(1), ++k) {
        auto d = [&](qint64 day) { return QDate(month.year(), month.month(), int(qMin<qint64>(day, 28))); };
        add(d(1), false, 145000, "USD", housing, "Rent", "home", rent);
        add(d(28), true, 520000 + (k % 6 == 5 ? 60000 : 0), "USD", salary, "Acme Corp", "work", pay);
        add(d(5), false, 3900, "USD", health, "Peak Fitness", "gym", gym);
        add(d(12), false, 1549, "USD", fun, "StreamFlix", "subscription", stream);
        add(d(rng.range(14, 18)), false, rng.range(9000, 14500), "USD", utilities,
            "City Power & Light", "bills", 0);
        add(d(rng.range(8, 10)), false, rng.range(5500, 6500), "USD", utilities, "FiberNet",
            "bills, internet", 0);
        static const char *const shops[] = {"Whole Foods Market", "Trader Joe's",
                                            "Farmers Market", "Costco"};
        for (int w = 0; w < 4; ++w) {
            const char *shop = rng.pick(shops);
            add(d(3 + w * 7 + rng.range(0, 2)), false, rng.range(4500, 13500), "USD", groceries,
                QString::fromUtf8(shop), "weekly", 0);
        }
        static const char *const places[] = {"Blue Bottle Coffee", "Tartine", "Sushi Ran",
                                             "Pizzeria Delfina", "Taqueria Cancun",
                                             "The Ramen Bar"};
        for (qint64 i = 0, m = rng.range(5, 9); i < m; ++i) {
            const QString place = QString::fromUtf8(rng.pick(places));
            const qint64 cents = place.contains(QLatin1String("Coffee")) ? rng.range(450, 900)
                                                                          : rng.range(1800, 7500);
            add(d(rng.range(1, 28)), false, cents, "USD", dining, place, "", 0);
        }
        static const struct { const char *who; qint64 lo, hi; } rides[] = {
            {"Lyft", 900, 3200}, {"Muni", 250, 250}, {"Shell", 3500, 6500}};
        for (qint64 i = 0, m = rng.range(6, 12); i < m; ++i) {
            const auto &r = rides[rng.range(0, 2)];
            add(d(rng.range(1, 28)), false, rng.range(r.lo, r.hi), "USD", transport,
                QString::fromLatin1(r.who), "", 0);
        }
        static const char *const stores[] = {"Uniqlo", "Apple Store", "Target", "REI", "Amazon"};
        for (qint64 i = 0, m = rng.range(1, 3); i < m; ++i) {
            const char *s = rng.pick(stores);
            add(d(rng.range(1, 28)), false, rng.range(2000, 18000), "USD", shopping,
                QString::fromLatin1(s), "", 0);
        }
        static const char *const outings[] = {"Cinema", "Concert tickets", "Bookshop", "Museum"};
        for (qint64 i = 0, m = rng.range(1, 3); i < m; ++i) {
            const char *w = rng.pick(outings);
            add(d(rng.range(1, 28)), false, rng.range(1500, 9000), "USD", fun,
                QString::fromLatin1(w), "", 0);
        }
        if (k == 7) { // a week in Lisbon, paid in euros
            add(d(9), false, 68000, "EUR", transport, "TAP Air Portugal", "travel, lisbon", 0);
            add(d(10), false, 84000, "EUR", housing, "Hotel Avenida", "travel, lisbon", 0);
            add(d(11), false, 4200, "EUR", dining, "Time Out Market", "travel, lisbon", 0);
            add(d(12), false, 1150, "EUR", dining, QStringLiteral("Pastéis de Belém"),
                "travel, lisbon", 0);
            add(d(13), false, 2300, "EUR", transport, "Uber Lisboa", "travel, lisbon", 0);
        }
    }
    const struct { int cat; qint64 limit; } budgets[] = {
        {groceries, 70000}, {dining, 25000}, {transport, 30000},
        {fun, 20000},       {shopping, 30000}, {utilities, 22000}};
    for (const auto &b : budgets)
        setBudget(b.cat, b.limit);
    QSqlDatabase::database().commit();
    return n;
}

} // namespace Store
