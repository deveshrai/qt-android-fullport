// The app's logic: the food database and recipe book, understanding a meal in plain
// words (built in, or with a language model), adding nutrition up, and the diary, plan and
// goals, saved as JSON in the app's data folder.
//
// An item is a map: {name, amount, unit (index into units), grams, per100: {kcal, protein,
// carbs, fat, sat, fiber, sugar, sodium, gi}, piece, slice, cup}.
#pragma once
#include <QDate>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class QNetworkAccessManager;

class Nutrition : public QObject
{
    Q_OBJECT
public:
    explicit Nutrition(QObject *parent = nullptr);

    QStringList units() const;
    QStringList mealTypes() const;
    QVariantMap goals() const { return m_data.value(QStringLiteral("goals")).toObject().toVariantMap(); }
    bool aiBusy() const { return m_aiBusy; }

    // Understanding.
    QVariantMap understand(const QString &text) const; // {items, recipe, unknown, source}
    void understandWithAi(const QString &text);        // → understood() or aiFailed()
    void testAi(const QString &url, const QString &model); // → aiTested(ok, message)
    QVariantMap withAmount(const QVariantMap &item, double amount, int unit) const;
    QVariantMap renamed(const QVariantMap &item, const QString &name) const; // a database food by that name, keeping the amount
    QVariantMap totals(const QVariantList &items) const;
    QVariantList label(const QVariantMap &totals) const; // [{name, amount, dv, bold, indent}]
    int mealLevel(double gl) const { return gl >= 20 ? 2 : gl > 10 ? 1 : 0; }
    int dayLevel(double gl) const { return gl >= 120 ? 2 : gl >= 80 ? 1 : 0; }

    // The diary.
    void logMeal(const QString &type, const QString &text, const QVariantList &items, const QString &recipe, const QString &source,
                             const QString &day = {});
    void removeMeal(const QString &day, int index);
    QVariantList meals(const QString &day) const;  // [{type, time, text, recipe, source, items, totals}]
    QVariantMap dayTotals(const QString &day) const;
    QVariantList history(int days) const;          // [{day, kcal, protein, carbs, fat, weight}] oldest first
    void setWeight(const QString &day, double kg);
    static QString today() { return QDate::currentDate().toString(Qt::ISODate); }

    // The plan: a week (Monday first) of slots by meal type.
    QVariantList recipes() const;                  // [{name, kcal, protein, carbs, fat}]
    QString planned(int weekday, const QString &type) const;
    void plan(int weekday, const QString &type, const QString &recipe);
    void fillPlan();
    int logTodaysPlan();
    double plannedKcal(int weekday) const;

    // Foods.
    QVariantList foods(const QString &search) const;
    void lookUpBarcode(const QString &code);       // → barcodeFound(food) or barcodeFailed(message)
    void addFood(const QVariantMap &food);

    void setGoal(const QString &key, const QVariant &value);
    void resetData();

signals:
    void changed();
    void aiBusyChanged();
    void understood(const QVariantMap &result);
    void aiFailed(const QString &message);
    void aiTested(bool ok, const QString &message);
    void barcodeFound(const QVariantMap &food);
    void barcodeFailed(const QString &message);

private:
    struct Food {
        QString name;
        QStringList aliases;
        QVariantMap per100;
        double piece = 0, slice = 0, cup = 0;
    };
    struct Recipe {
        QString name;
        QStringList aliases;
        QList<QPair<QString, double>> items;
    };
    void loadTables();
    const Food *find(const QString &text) const;
    const Recipe *findRecipe(const QString &text) const;
    QVariantMap item(const Food &f, double amount, int unit) const;
    QVariantMap phraseItem(const QString &phrase) const;
    QVariantMap recipeTotals(const Recipe &r) const;
    void save();
    void touch();
    void loadSample();
    QJsonObject m_data;
    QList<Food> m_foods;
    QList<Recipe> m_recipes;
    QString m_file;
    bool m_aiBusy = false;
    QNetworkAccessManager *m_net;
};
