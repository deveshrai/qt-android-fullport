// The ledger: an SQLite database (Qt SQL) with categories, transactions, recurring rules,
// exchange rates and budgets. Amounts are integer cents; every transaction also stores its
// amount in the base currency (USD) so totals are plain sums.
#pragma once

#include <QColor>
#include <QDate>
#include <QList>
#include <QString>

namespace Store {

struct Category
{
    int id = 0;
    QString name;
    QColor color;
    qint64 budget = 0; // monthly limit in cents, 0 = none
};

struct Tx
{
    int id = 0;
    QDate date;
    bool income = false;
    qint64 amount = 0; // cents, positive
    QString currency = QStringLiteral("USD");
    int category = 0;
    QString payee;
    QString tags;
    QString note;
};

struct Rule
{
    int id = 0;
    bool income = false;
    qint64 amount = 0;
    QString currency = QStringLiteral("USD");
    int category = 0;
    QString payee;
    QString tags;
    QDate next;
    bool active = true;
};

struct CategoryTotal
{
    Category category;
    qint64 spent = 0;
};

// Opens (creating) the database in the app's data folder; loads a year of sample data
// the first time. Returns an error message, or an empty string.
QString open();

QList<Category> categories();
Category category(int id);
void setBudget(int categoryId, qint64 cents);

int saveTx(const Tx &tx); // inserts when tx.id == 0
Tx tx(int id);
void deleteTx(int id);

QList<Rule> rules();
void setRuleActive(int id, bool active);
void deleteRule(int id);
int postDueRules(const QDate &today); // returns how many transactions were posted

double rate(const QString &currency); // units of USD per unit of currency
qint64 toBase(qint64 cents, const QString &currency);

// Month totals in base currency.
qint64 income(const QDate &month);
qint64 spending(const QDate &month);
QList<CategoryTotal> spendingByCategory(const QDate &month);
qint64 averageSpending(int categoryId, const QDate &month, int monthsBefore);
qint64 dueRuleSpending(int categoryId, const QDate &from, const QDate &to);

void deleteAll();
int loadSample(const QDate &today);

QString exportCsv(const QDate &month, const QString &path);

} // namespace Store
