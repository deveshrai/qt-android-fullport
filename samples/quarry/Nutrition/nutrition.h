// The app's logic for QML: the food database and recipe book, understanding a meal in plain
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
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;

class Nutrition : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QStringList units READ units CONSTANT)
    Q_PROPERTY(QStringList mealTypes READ mealTypes CONSTANT)
    Q_PROPERTY(QVariantMap goals READ goals NOTIFY changed)
    Q_PROPERTY(int revision READ revision NOTIFY changed) // bindings re-read when it moves
    Q_PROPERTY(bool aiBusy READ aiBusy NOTIFY aiBusyChanged)
public:
    explicit Nutrition(QObject *parent = nullptr);

    QStringList units() const;
    QStringList mealTypes() const;
    QVariantMap goals() const { return m_data.value(QStringLiteral("goals")).toObject().toVariantMap(); }
    int revision() const { return m_revision; }
    bool aiBusy() const { return m_aiBusy; }

    // Understanding.
    Q_INVOKABLE QVariantMap understand(const QString &text) const; // {items, recipe, unknown, source}
    Q_INVOKABLE void understandWithAi(const QString &text);        // → understood() or aiFailed()
    Q_INVOKABLE void testAi(const QString &url, const QString &model); // → aiTested(ok, message)
    Q_INVOKABLE QVariantMap withAmount(const QVariantMap &item, double amount, int unit) const;
    Q_INVOKABLE QVariantMap renamed(const QVariantMap &item, const QString &name) const; // a database food by that name, keeping the amount
    Q_INVOKABLE QVariantMap totals(const QVariantList &items) const;
    Q_INVOKABLE QVariantList label(const QVariantMap &totals) const; // [{name, amount, dv, bold, indent}]
    Q_INVOKABLE int mealLevel(double gl) const { return gl >= 20 ? 2 : gl > 10 ? 1 : 0; }
    Q_INVOKABLE int dayLevel(double gl) const { return gl >= 120 ? 2 : gl >= 80 ? 1 : 0; }

    // The diary.
    Q_INVOKABLE void logMeal(const QString &type, const QString &text, const QVariantList &items, const QString &recipe, const QString &source,
                             const QString &day = {});
    Q_INVOKABLE void removeMeal(const QString &day, int index);
    Q_INVOKABLE QVariantList meals(const QString &day) const;  // [{type, time, text, recipe, source, items, totals}]
    Q_INVOKABLE QVariantMap dayTotals(const QString &day) const;
    Q_INVOKABLE QVariantList history(int days) const;          // [{day, kcal, protein, carbs, fat, weight}] oldest first
    Q_INVOKABLE void setWeight(const QString &day, double kg);
    Q_INVOKABLE static QString today() { return QDate::currentDate().toString(Qt::ISODate); }

    // The plan: a week (Monday first) of slots by meal type.
    Q_INVOKABLE QVariantList recipes() const;                  // [{name, kcal, protein, carbs, fat}]
    Q_INVOKABLE QString planned(int weekday, const QString &type) const;
    Q_INVOKABLE void plan(int weekday, const QString &type, const QString &recipe);
    Q_INVOKABLE void fillPlan();
    Q_INVOKABLE int logTodaysPlan();
    Q_INVOKABLE double plannedKcal(int weekday) const;

    // Foods.
    Q_INVOKABLE QVariantList foods(const QString &search) const;
    Q_INVOKABLE void lookUpBarcode(const QString &code);       // → barcodeFound(food) or barcodeFailed(message)
    Q_INVOKABLE void addFood(const QVariantMap &food);

    Q_INVOKABLE void setGoal(const QString &key, const QVariant &value);
    Q_INVOKABLE void resetData();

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
    int m_revision = 0;
    bool m_aiBusy = false;
    QNetworkAccessManager *m_net;
};
