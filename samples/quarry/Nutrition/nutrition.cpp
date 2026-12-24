#include "nutrition.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTime>

#include <cmath>

static const QStringList kUnits{QStringLiteral("g"), QStringLiteral("ml"), QStringLiteral("oz"), QStringLiteral("cup"), QStringLiteral("tbsp"),
                                QStringLiteral("tsp"), QStringLiteral("slice"), QStringLiteral("piece"), QStringLiteral("serving")};
static const char *kNutrients[] = {"kcal", "protein", "carbs", "fat", "sat", "fiber", "sugar", "sodium", "gi"};

Nutrition::Nutrition(QObject *parent)
    : QObject(parent), m_net(new QNetworkAccessManager(this))
{
    loadTables();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    m_file = dir + QStringLiteral("/nutrition.json");
    QFile f(m_file);
    if (f.open(QIODevice::ReadOnly))
        m_data = QJsonDocument::fromJson(f.readAll()).object();
    if (!m_data.contains(QStringLiteral("goals")))
        loadSample();
    // Foods added by barcode or by hand.
    for (const QJsonValue &v : m_data.value(QStringLiteral("foods")).toArray()) {
        Food food;
        food.name = v[QStringLiteral("name")].toString();
        food.per100 = v[QStringLiteral("per100")].toObject().toVariantMap();
        food.piece = v[QStringLiteral("piece")].toDouble();
        m_foods.prepend(food);
    }
}

QStringList Nutrition::units() const { return kUnits; }
QStringList Nutrition::mealTypes() const { return {tr("Breakfast"), tr("Lunch"), tr("Dinner"), tr("Snack")}; }

// --- The tables (data/foods.txt, data/recipes.txt) ---

void Nutrition::loadTables()
{
    QFile foods(QStringLiteral(":/qt/qml/Nutrition/data/foods.txt"));
    if (!foods.open(QIODevice::ReadOnly))
        return;
    for (const QString &line : QString::fromUtf8(foods.readAll()).split(QLatin1Char('\n'))) {
        const QStringList p = line.split(QLatin1Char('|'));
        if (line.startsWith(QLatin1Char('#')) || p.size() != 4)
            continue;
        Food f;
        f.name = p[0];
        for (const QString &a : p[1].split(QLatin1Char(',')))
            if (!a.trimmed().isEmpty())
                f.aliases << a.trimmed().toLower();
        const QStringList v = p[2].split(QLatin1Char(' '), Qt::SkipEmptyParts);
        for (int i = 0; i < 9; ++i)
            f.per100[QLatin1String(kNutrients[i])] = v.value(i).toDouble();
        const QStringList w = p[3].split(QLatin1Char(' '), Qt::SkipEmptyParts);
        f.piece = w.value(0).toDouble();
        f.slice = w.value(1).toDouble();
        f.cup = w.value(2).toDouble();
        m_foods << f;
    }
    QFile recipes(QStringLiteral(":/qt/qml/Nutrition/data/recipes.txt"));
    if (!recipes.open(QIODevice::ReadOnly))
        return;
    for (const QString &line : QString::fromUtf8(recipes.readAll()).split(QLatin1Char('\n'))) {
        const QStringList p = line.split(QLatin1Char('|'));
        if (line.startsWith(QLatin1Char('#')) || p.size() != 4)
            continue;
        Recipe r;
        r.name = p[0];
        for (const QString &a : p[1].split(QLatin1Char(',')))
            r.aliases << a.trimmed().toLower();
        for (const QString &i : p[3].split(QLatin1Char(';'))) {
            const int colon = i.lastIndexOf(QLatin1Char(':'));
            if (colon > 0)
                r.items.append({i.left(colon).trimmed(), i.mid(colon + 1).toDouble()});
        }
        m_recipes << r;
    }
}

static QString words(const QString &s)
{
    QString out = s;
    for (QChar &c : out)
        if (!c.isLetterOrNumber())
            c = QLatin1Char(' ');
    return QLatin1Char(' ') + out.simplified() + QLatin1Char(' ');
}

// The food whose name or an alias matches: exactly, else the longest name contained in the
// text, else one that starts with it.
const Nutrition::Food *Nutrition::find(const QString &text) const
{
    const QString t = text.trimmed().toLower();
    if (t.isEmpty())
        return nullptr;
    for (const Food &f : m_foods)
        if (f.name.toLower() == t || f.aliases.contains(t))
            return &f;
    const QString tw = words(t);
    const Food *best = nullptr;
    qsizetype bestLen = 0;
    for (const Food &f : m_foods)
        for (const QString &n : QStringList{f.name.toLower()} + f.aliases)
            if (n.size() >= 3 && n.size() > bestLen && tw.contains(words(n))) {
                best = &f;
                bestLen = n.size();
            }
    if (best)
        return best;
    if (t.size() >= 3)
        for (const Food &f : m_foods)
            for (const QString &n : QStringList{f.name.toLower()} + f.aliases)
                if (n.startsWith(t))
                    return &f;
    return nullptr;
}

const Nutrition::Recipe *Nutrition::findRecipe(const QString &text) const
{
    const QString t = words(text.toLower());
    const Recipe *best = nullptr;
    qsizetype bestLen = 0;
    for (const Recipe &r : m_recipes)
        for (const QString &n : QStringList{r.name.toLower()} + r.aliases)
            if (!n.isEmpty() && n.size() > bestLen && t.contains(words(n))) {
                best = &r;
                bestLen = n.size();
            }
    return best;
}

// --- Understanding ---

static double gramsOf(double amount, int unit, double piece, double slice, double cup)
{
    auto per = [](double v, double fallback) { return v > 0 ? v : fallback; };
    switch (unit) {
    case 2: return amount * 28.35;
    case 3: return amount * per(cup, 240);
    case 4: return amount * 15;
    case 5: return amount * 5;
    case 6: return amount * per(slice, 30);
    case 7: case 8: return amount * per(piece, 100);
    default: return amount;
    }
}

QVariantMap Nutrition::item(const Food &f, double amount, int unit) const
{
    QVariantMap it{{QStringLiteral("name"), f.name}, {QStringLiteral("amount"), amount}, {QStringLiteral("unit"), unit},
                   {QStringLiteral("per100"), f.per100}, {QStringLiteral("piece"), f.piece}, {QStringLiteral("slice"), f.slice},
                   {QStringLiteral("cup"), f.cup}};
    return withAmount(it, amount, unit);
}

QVariantMap Nutrition::withAmount(const QVariantMap &source, double amount, int unit) const
{
    QVariantMap it = source;
    it[QStringLiteral("amount")] = amount;
    it[QStringLiteral("unit")] = unit;
    const double g = gramsOf(amount, unit, it.value(QStringLiteral("piece")).toDouble(), it.value(QStringLiteral("slice")).toDouble(),
                             it.value(QStringLiteral("cup")).toDouble());
    it[QStringLiteral("grams")] = g;
    const QVariantMap n = it.value(QStringLiteral("per100")).toMap();
    for (const char *k : {"kcal", "protein", "carbs", "fat", "fiber"})
        it[QLatin1String(k)] = n.value(QLatin1String(k)).toDouble() * g / 100;
    const double avail = std::max(0.0, n.value(QStringLiteral("carbs")).toDouble() - n.value(QStringLiteral("fiber")).toDouble()) * g / 100;
    it[QStringLiteral("gl")] = n.value(QStringLiteral("gi")).toDouble() * avail / 100;
    return it;
}

QVariantMap Nutrition::renamed(const QVariantMap &source, const QString &name) const
{
    const Food *f = find(name);
    if (!f)
        return source;
    return item(*f, source.value(QStringLiteral("amount")).toDouble(), source.value(QStringLiteral("unit")).toInt());
}

static double numberWord(const QString &w, bool *ok)
{
    static const QHash<QString, double> words{{QStringLiteral("a"), 1}, {QStringLiteral("an"), 1}, {QStringLiteral("one"), 1},
        {QStringLiteral("single"), 1}, {QStringLiteral("two"), 2}, {QStringLiteral("couple"), 2}, {QStringLiteral("pair"), 2},
        {QStringLiteral("three"), 3}, {QStringLiteral("four"), 4}, {QStringLiteral("five"), 5}, {QStringLiteral("six"), 6},
        {QStringLiteral("seven"), 7}, {QStringLiteral("eight"), 8}, {QStringLiteral("nine"), 9}, {QStringLiteral("ten"), 10},
        {QStringLiteral("dozen"), 12}, {QStringLiteral("half"), 0.5}, {QStringLiteral("quarter"), 0.25}, {QStringLiteral("some"), 2},
        {QStringLiteral("few"), 2}};
    if (w.contains(QLatin1Char('/'))) {
        bool a = false, b = false;
        const double n = w.section(QLatin1Char('/'), 0, 0).toDouble(&a), d = w.section(QLatin1Char('/'), 1, 1).toDouble(&b);
        *ok = a && b;
        return *ok ? n / std::max(d, 1.0) : 0;
    }
    const double v = w.toDouble(ok);
    if (*ok)
        return v;
    *ok = words.contains(w);
    return words.value(w);
}

// A unit word: (index into the units, how many of it).
static bool unitWord(QString w, int *unit, double *times)
{
    while (w.endsWith(QLatin1Char('.')))
        w.chop(1);
    struct U { const char *words; int unit; double times; };
    static const U table[] = {{"g gram grams gr", 0, 1}, {"kg kilo kilos", 0, 1000}, {"ml millilitre milliliter milliliters millilitres", 1, 1},
                              {"l litre liter litres liters", 1, 1000}, {"oz ounce ounces", 2, 1}, {"lb lbs pound pounds", 2, 16},
                              {"cup cups mug mugs glass glasses", 3, 1}, {"bowl bowls", 3, 1.5}, {"tbsp tablespoon tablespoons", 4, 1},
                              {"tsp teaspoon teaspoons dash", 5, 1}, {"slice slices", 6, 1}, {"piece pieces whole", 7, 1},
                              {"serving servings portion portions plate plateful", 8, 1}, {"handful handfuls", 0, 30}, {"can cans tin", 1, 330},
                              {"pat knob", 0, 7}, {"splash", 1, 30}};
    for (const U &u : table)
        if (QString::fromLatin1(u.words).split(QLatin1Char(' ')).contains(w)) {
            *unit = u.unit;
            *times = u.times;
            return true;
        }
    return false;
}

static const QStringList kFiller{QStringLiteral("of"), QStringLiteral("with"), QStringLiteral("some"), QStringLiteral("and"), QStringLiteral("a"),
    QStringLiteral("an"), QStringLiteral("the"), QStringLiteral("had"), QStringLiteral("ate"), QStringLiteral("i"), QStringLiteral("for"),
    QStringLiteral("my"), QStringLiteral("plus"), QStringLiteral("small"), QStringLiteral("large"), QStringLiteral("big"), QStringLiteral("medium"),
    QStringLiteral("cooked"), QStringLiteral("fresh"), QStringLiteral("little"), QStringLiteral("bit")};

// A meal's text in item phrases: at commas, "and", "with", "plus", "+" and new lines.
static QStringList phrases(const QString &text)
{
    QString t = QLatin1Char(' ') + text.toLower() + QLatin1Char(' ');
    for (QChar c : {QLatin1Char('\n'), QLatin1Char(';'), QLatin1Char('+'), QLatin1Char('&')})
        t.replace(c, QLatin1Char(','));
    for (const char *w : {" and ", " with ", " plus "})
        t.replace(QLatin1String(w), QStringLiteral(","));
    QStringList out;
    for (const QString &p : t.split(QLatin1Char(',')))
        if (!p.trimmed().isEmpty())
            out << p.trimmed();
    return out;
}

// "2 slices of sourdough" → 2 slices of Sourdough bread.
QVariantMap Nutrition::phraseItem(const QString &phrase) const
{
    QStringList ws;
    for (QString w : phrase.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        w.remove(QRegularExpression(QStringLiteral("^[^\\w/.]+|[^\\w/.]+$")));
        if (!w.isEmpty())
            ws << w;
    }
    double amount = -1, times = 1;
    int unit = -1;
    QStringList rest;
    for (const QString &w : ws) {
        bool ok = false;
        // "200g", "1.5kg"
        const int split = int(w.indexOf(QRegularExpression(QStringLiteral("[a-z]"))));
        if (split > 0) {
            const double n = numberWord(w.left(split), &ok);
            int u;
            if (ok && unitWord(w.mid(split), &u, &times)) {
                amount = n * times;
                unit = u;
                continue;
            }
        }
        if (amount < 0 && unit < 0 && rest.isEmpty()) {
            const double n = numberWord(w, &ok);
            if (ok) {
                amount = n;
                continue;
            }
        }
        int u;
        if (unit < 0 && rest.isEmpty() && unitWord(w, &u, &times)) {
            unit = u;
            amount = (amount < 0 ? 1 : amount) * times;
            continue;
        }
        if (!kFiller.contains(w) || !rest.isEmpty())
            rest << w;
    }
    if ((ws.contains(QStringLiteral("glass")) || ws.contains(QStringLiteral("glasses"))) // "a glass of red"
        && (rest == QStringList{QStringLiteral("red")} || rest == QStringList{QStringLiteral("white")}))
        rest << QStringLiteral("wine");
    const Food *f = find(rest.join(QLatin1Char(' ')));
    if (!f)
        return {};
    if (unit >= 0)
        return item(*f, amount < 0 ? 1 : amount, unit);
    if (amount >= 0) { // a count of something that comes in pieces or slices
        if (f->piece > 0) return item(*f, amount, 7);
        if (f->slice > 0) return item(*f, amount, 6);
        if (f->cup > 0 && amount < 5) return item(*f, amount, 3);
        return item(*f, amount * 100, 0);
    }
    if (f->piece > 0) return item(*f, 1, 7); // no amount: a usual portion
    if (f->slice > 0) return item(*f, 1, 6);
    if (f->cup > 0) return item(*f, 1, 3);
    return item(*f, 100, 0);
}

QVariantMap Nutrition::understand(const QString &text) const
{
    QVariantList items;
    QStringList unknown;
    QString recipeName;
    QString rest = text;
    if (const Recipe *r = findRecipe(text)) {
        recipeName = r->name;
        for (const auto &[name, g] : r->items)
            if (const Food *f = find(name))
                items << item(*f, g, 0);
        // What's said besides the dish ("… and a cola"); longest names first.
        QStringList names = r->aliases;
        names << r->name.toLower();
        std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) { return a.size() > b.size(); });
        rest = text.toLower();
        for (const QString &n : names)
            if (!n.isEmpty())
                rest.replace(n, QStringLiteral(","));
    }
    for (const QString &p : phrases(rest)) {
        const QVariantMap it = phraseItem(p);
        if (!it.isEmpty())
            items << it;
        else if (recipeName.isEmpty()) {
            bool meaningful = false;
            for (const QString &w : p.split(QLatin1Char(' '), Qt::SkipEmptyParts))
                meaningful |= !kFiller.contains(w);
            if (meaningful)
                unknown << p;
        }
    }
    return {{QStringLiteral("items"), items}, {QStringLiteral("recipe"), recipeName}, {QStringLiteral("unknown"), unknown},
            {QStringLiteral("source"), tr("the built-in database")}};
}

// --- With a language model (Ollama, or any OpenAI-compatible server) ---

static const char kPrompt[] = "You are a nutrition assistant. The user describes what they ate. Answer in JSON only: "
    "{\"dish\": the name of the dish if it is a known recipe, else \"\", \"items\": [{\"food\": a plain food name, "
    "\"grams\": a realistic weight, \"kcal\": per 100 g, \"protein\": g per 100 g, \"carbs\": g per 100 g, \"fat\": g per 100 g, "
    "\"fiber\": g per 100 g, \"sugar\": g per 100 g, \"gi\": glycemic index or 0}]}. Split dishes into their ingredients. "
    "Use typical portion sizes when no amount is given.";

static bool isOllama(const QString &url) { return url.contains(QLatin1String(":11434")) || url.endsWith(QLatin1String("/api")); }

static QString baseUrl(QString url)
{
    url = url.trimmed();
    while (url.endsWith(QLatin1Char('/')))
        url.chop(1);
    for (const char *suffix : {"/api", "/v1"})
        if (url.endsWith(QLatin1String(suffix)))
            url.chop(int(strlen(suffix)));
    return url;
}

void Nutrition::understandWithAi(const QString &text)
{
    const QVariantMap g = goals();
    const QString url = g.value(QStringLiteral("aiUrl")).toString(), model = g.value(QStringLiteral("aiModel")).toString();
    if (url.isEmpty() || model.isEmpty()) {
        emit aiFailed(tr("Set the AI's server and model in Goals."));
        return;
    }
    const QJsonArray messages{QJsonObject{{QStringLiteral("role"), QStringLiteral("system")}, {QStringLiteral("content"), QString::fromLatin1(kPrompt)}},
                              QJsonObject{{QStringLiteral("role"), QStringLiteral("user")}, {QStringLiteral("content"), text}}};
    QJsonObject body{{QStringLiteral("model"), model}, {QStringLiteral("messages"), messages}};
    QString endpoint;
    if (isOllama(url)) {
        body[QStringLiteral("stream")] = false;
        body[QStringLiteral("format")] = QStringLiteral("json");
        body[QStringLiteral("options")] = QJsonObject{{QStringLiteral("temperature"), 0}};
        endpoint = baseUrl(url) + QStringLiteral("/api/chat");
    } else {
        body[QStringLiteral("temperature")] = 0;
        endpoint = baseUrl(url) + QStringLiteral("/v1/chat/completions");
    }
    QNetworkRequest request{QUrl(endpoint)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(120000);
    QNetworkReply *reply = m_net->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    m_aiBusy = true;
    emit aiBusyChanged();
    connect(reply, &QNetworkReply::finished, this, [this, reply, model] {
        reply->deleteLater();
        m_aiBusy = false;
        emit aiBusyChanged();
        if (reply->error() != QNetworkReply::NoError) {
            emit aiFailed(tr("The AI didn't answer: %1").arg(reply->errorString()));
            return;
        }
        const QJsonObject v = QJsonDocument::fromJson(reply->readAll()).object();
        QString answer = v.value(QStringLiteral("message")).toObject().value(QStringLiteral("content")).toString();
        if (answer.isEmpty())
            answer = v.value(QStringLiteral("choices")).toArray().at(0).toObject().value(QStringLiteral("message")).toObject().value(QStringLiteral("content")).toString();
        const qsizetype start = answer.indexOf(QLatin1Char('{')), end = answer.lastIndexOf(QLatin1Char('}'));
        const QJsonObject meal = start >= 0 && end > start ? QJsonDocument::fromJson(answer.mid(start, end - start + 1).toUtf8()).object() : QJsonObject();
        QVariantList items;
        for (const QJsonValue &it : meal.value(QStringLiteral("items")).toArray()) {
            const QString name = it[QStringLiteral("food")].toString().trimmed();
            if (name.isEmpty())
                continue;
            const double grams = std::clamp(it[QStringLiteral("grams")].toDouble(), 1.0, 2000.0);
            // Foods the database has keep its values; others take the model's estimate.
            if (const Food *f = find(name)) {
                items << item(*f, std::round(grams), 0);
                continue;
            }
            Food guess;
            guess.name = name.left(1).toUpper() + name.mid(1);
            for (const char *k : kNutrients)
                guess.per100[QLatin1String(k)] = std::max(0.0, it[QLatin1String(k)].toDouble());
            items << item(guess, std::round(grams), 0);
        }
        if (items.isEmpty()) {
            emit aiFailed(tr("The model didn't find any food in that."));
            return;
        }
        emit understood({{QStringLiteral("items"), items}, {QStringLiteral("recipe"), meal.value(QStringLiteral("dish")).toString()},
                         {QStringLiteral("unknown"), QStringList()}, {QStringLiteral("source"), tr("AI (%1)").arg(model)}});
    });
}

void Nutrition::testAi(const QString &url, const QString &model)
{
    const QString endpoint = baseUrl(url) + (isOllama(url) ? QStringLiteral("/api/tags") : QStringLiteral("/v1/models"));
    QNetworkRequest request{QUrl(endpoint)};
    request.setTransferTimeout(8000);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, model] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit aiTested(false, tr("No answer: %1").arg(reply->errorString()));
            return;
        }
        const QJsonObject v = QJsonDocument::fromJson(reply->readAll()).object();
        QStringList names;
        for (const QJsonValue &m : v.value(QStringLiteral("models")).toArray())
            names << m[QStringLiteral("name")].toString();
        for (const QJsonValue &m : v.value(QStringLiteral("data")).toArray())
            names << m[QStringLiteral("id")].toString();
        const bool has = names.contains(model) || names.contains(model + QStringLiteral(":latest"));
        emit aiTested(has, has ? tr("Connected; %1 is there.").arg(model)
                               : tr("Connected, but %1 isn't one of its models: %2").arg(model, names.join(QStringLiteral(", "))));
    });
}

// --- Adding up ---

QVariantMap Nutrition::totals(const QVariantList &items) const
{
    QVariantMap t;
    double giCarbs = 0;
    for (const QVariant &v : items) {
        const QVariantMap it = v.toMap();
        const QVariantMap n = it.value(QStringLiteral("per100")).toMap();
        const double k = it.value(QStringLiteral("grams")).toDouble() / 100;
        for (const char *key : {"kcal", "protein", "carbs", "fat", "sat", "fiber", "sugar", "sodium"})
            t[QLatin1String(key)] = t.value(QLatin1String(key)).toDouble() + n.value(QLatin1String(key)).toDouble() * k;
        const double avail = std::max(0.0, n.value(QStringLiteral("carbs")).toDouble() - n.value(QStringLiteral("fiber")).toDouble()) * k;
        const double gi = n.value(QStringLiteral("gi")).toDouble();
        t[QStringLiteral("gl")] = t.value(QStringLiteral("gl")).toDouble() + gi * avail / 100;
        giCarbs += gi > 0 ? avail : 0;
        t[QStringLiteral("grams")] = t.value(QStringLiteral("grams")).toDouble() + k * 100;
    }
    for (const char *key : {"kcal", "protein", "carbs", "fat", "sat", "fiber", "sugar", "sodium", "gl", "grams"})
        if (!t.contains(QLatin1String(key)))
            t[QLatin1String(key)] = 0.0;
    t[QStringLiteral("gi")] = giCarbs > 1 ? t.value(QStringLiteral("gl")).toDouble() * 100 / giCarbs : -1.0;
    return t;
}

QVariantList Nutrition::label(const QVariantMap &t) const
{
    auto d = [&t](const char *k) { return t.value(QLatin1String(k)).toDouble(); };
    auto g = [](double v) { return v > 0 && v < 1 ? QStringLiteral("<1g") : QString::number(std::round(v)) + QStringLiteral("g"); };
    auto dv = [](double v, double daily) { return QString::number(std::round(100 * v / daily)) + QStringLiteral("%"); };
    auto line = [](const QString &name, const QString &amount, const QString &pct, bool bold, bool indent) {
        return QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("amount"), amount}, {QStringLiteral("dv"), pct},
                           {QStringLiteral("bold"), bold}, {QStringLiteral("indent"), indent}};
    };
    return {line(tr("Total Fat"), g(d("fat")), dv(d("fat"), 78), true, false), line(tr("Saturated Fat"), g(d("sat")), dv(d("sat"), 20), false, true),
            line(tr("Sodium"), QString::number(std::round(d("sodium"))) + QStringLiteral("mg"), dv(d("sodium"), 2300), true, false),
            line(tr("Total Carbohydrate"), g(d("carbs")), dv(d("carbs"), 275), true, false),
            line(tr("Dietary Fiber"), g(d("fiber")), dv(d("fiber"), 28), false, true), line(tr("Total Sugars"), g(d("sugar")), QString(), false, true),
            line(tr("Protein"), g(d("protein")), dv(d("protein"), 50), true, false)};
}

// --- The diary ---

void Nutrition::touch()
{
    ++m_revision;
    save();
    emit changed();
}

void Nutrition::save()
{
    QFile f(m_file);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(m_data).toJson(QJsonDocument::Compact));
}

void Nutrition::logMeal(const QString &type, const QString &text, const QVariantList &items, const QString &recipe, const QString &source, const QString &dayText)
{
    const QString day = dayText.isEmpty() ? today() : dayText;
    QJsonObject days = m_data.value(QStringLiteral("days")).toObject();
    QJsonObject d = days.value(day).toObject();
    QJsonArray meals = d.value(QStringLiteral("meals")).toArray();
    meals.append(QJsonObject{{QStringLiteral("type"), type}, {QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm"))},
                             {QStringLiteral("text"), text}, {QStringLiteral("recipe"), recipe}, {QStringLiteral("source"), source},
                             {QStringLiteral("items"), QJsonArray::fromVariantList(items)}});
    d[QStringLiteral("meals")] = meals;
    days[day] = d;
    m_data[QStringLiteral("days")] = days;
    touch();
}

void Nutrition::removeMeal(const QString &day, int index)
{
    QJsonObject days = m_data.value(QStringLiteral("days")).toObject();
    QJsonObject d = days.value(day).toObject();
    QJsonArray meals = d.value(QStringLiteral("meals")).toArray();
    if (index < 0 || index >= meals.size())
        return;
    meals.removeAt(index);
    d[QStringLiteral("meals")] = meals;
    days[day] = d;
    m_data[QStringLiteral("days")] = days;
    touch();
}

QVariantList Nutrition::meals(const QString &day) const
{
    QVariantList out;
    for (const QJsonValue &m : m_data.value(QStringLiteral("days")).toObject().value(day).toObject().value(QStringLiteral("meals")).toArray()) {
        QVariantMap meal = m.toObject().toVariantMap();
        meal[QStringLiteral("totals")] = totals(meal.value(QStringLiteral("items")).toList());
        out << meal;
    }
    return out;
}

QVariantMap Nutrition::dayTotals(const QString &day) const
{
    QVariantList items;
    for (const QVariant &m : meals(day))
        items += m.toMap().value(QStringLiteral("items")).toList();
    return totals(items);
}

QVariantList Nutrition::history(int days) const
{
    QVariantList out;
    const QJsonObject all = m_data.value(QStringLiteral("days")).toObject();
    for (int i = days - 1; i >= 0; --i) {
        const QString day = QDate::currentDate().addDays(-i).toString(Qt::ISODate);
        QVariantMap row = dayTotals(day);
        row[QStringLiteral("day")] = day;
        row[QStringLiteral("logged")] = !meals(day).isEmpty();
        const QJsonValue w = all.value(day).toObject().value(QStringLiteral("weight"));
        row[QStringLiteral("weight")] = w.isDouble() ? w.toDouble() : -1.0;
        out << row;
    }
    return out;
}

void Nutrition::setWeight(const QString &day, double kg)
{
    QJsonObject days = m_data.value(QStringLiteral("days")).toObject();
    QJsonObject d = days.value(day).toObject();
    d[QStringLiteral("weight")] = kg;
    days[day] = d;
    m_data[QStringLiteral("days")] = days;
    touch();
}

// --- The plan ---

QVariantMap Nutrition::recipeTotals(const Recipe &r) const
{
    QVariantList items;
    for (const auto &[name, g] : r.items)
        if (const Food *f = find(name))
            items << item(*f, g, 0);
    QVariantMap t = totals(items);
    t[QStringLiteral("name")] = r.name;
    t[QStringLiteral("items")] = items;
    return t;
}

QVariantList Nutrition::recipes() const
{
    QVariantList out;
    for (const Recipe &r : m_recipes)
        out << recipeTotals(r);
    return out;
}

static QString slotKey(int weekday, const QString &type) { return QString::number(weekday) + QLatin1Char('|') + type; }

QString Nutrition::planned(int weekday, const QString &type) const
{
    return m_data.value(QStringLiteral("plan")).toObject().value(slotKey(weekday, type)).toString();
}

void Nutrition::plan(int weekday, const QString &type, const QString &recipe)
{
    QJsonObject p = m_data.value(QStringLiteral("plan")).toObject();
    if (recipe.isEmpty())
        p.remove(slotKey(weekday, type));
    else
        p[slotKey(weekday, type)] = recipe;
    m_data[QStringLiteral("plan")] = p;
    touch();
}

double Nutrition::plannedKcal(int weekday) const
{
    double kcal = 0;
    for (const QString &type : mealTypes())
        for (const Recipe &r : m_recipes)
            if (r.name == planned(weekday, type))
                kcal += recipeTotals(r).value(QStringLiteral("kcal")).toDouble();
    return kcal;
}

// Each empty slot gets the recipe nearest its share of the day's goal (a quarter for
// breakfast, a third each for lunch and dinner, the rest a snack), not repeating in a day.
void Nutrition::fillPlan()
{
    const double goal = goals().value(QStringLiteral("kcal")).toDouble();
    const double share[] = {0.25, 0.33, 0.33, 0.09};
    QJsonObject p = m_data.value(QStringLiteral("plan")).toObject();
    const QVariantList all = recipes();
    for (int day = 0; day < 7; ++day) {
        QStringList used;
        for (const QString &type : mealTypes())
            used << p.value(slotKey(day, type)).toString();
        for (int t = 0; t < 4; ++t) {
            const QString key = slotKey(day, mealTypes().at(t));
            if (p.contains(key))
                continue;
            QString best;
            double bestDiff = 1e9;
            for (int k = 0; k < all.size(); ++k) {
                // Start where the day differs, so the week isn't the same every day.
                const QVariantMap r = all.at((k + day * 5 + t * 3) % all.size()).toMap();
                const QString name = r.value(QStringLiteral("name")).toString();
                const double diff = std::abs(r.value(QStringLiteral("kcal")).toDouble() - goal * share[t]);
                if (!used.contains(name) && diff < bestDiff) {
                    best = name;
                    bestDiff = diff;
                }
            }
            p[key] = best;
            used << best;
        }
    }
    m_data[QStringLiteral("plan")] = p;
    touch();
}

int Nutrition::logTodaysPlan()
{
    const int weekday = QDate::currentDate().dayOfWeek() - 1;
    int n = 0;
    for (const QString &type : mealTypes())
        for (const Recipe &r : m_recipes)
            if (r.name == planned(weekday, type)) {
                logMeal(type, r.name, recipeTotals(r).value(QStringLiteral("items")).toList(), r.name, tr("the plan"));
                ++n;
            }
    return n;
}

// --- Foods ---

QVariantList Nutrition::foods(const QString &search) const
{
    QVariantList out;
    const QString s = search.trimmed().toLower();
    for (const Food &f : m_foods) {
        if (!s.isEmpty() && !f.name.toLower().contains(s) && !f.aliases.join(QLatin1Char(',')).contains(s))
            continue;
        QVariantMap row = f.per100;
        row[QStringLiteral("name")] = f.name;
        row[QStringLiteral("aliases")] = f.aliases.join(QStringLiteral(", "));
        row[QStringLiteral("piece")] = f.piece;
        out << row;
    }
    return out;
}

void Nutrition::lookUpBarcode(const QString &code)
{
    const QString digits = QString(code).remove(QRegularExpression(QStringLiteral("\\D")));
    if (digits.size() < 8) {
        emit barcodeFailed(tr("A barcode has 8 to 14 digits."));
        return;
    }
    QNetworkRequest request{QUrl(QStringLiteral("https://world.openfoodfacts.org/api/v2/product/%1.json?fields=product_name,brands,nutriments,serving_quantity").arg(digits))};
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Qt-nutrition-sample/1.0"));
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_net->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const QJsonObject v = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonObject p = v.value(QStringLiteral("product")).toObject();
        if (p.isEmpty()) {
            emit barcodeFailed(reply->error() != QNetworkReply::NoError && reply->error() != QNetworkReply::ContentNotFoundError
                                   ? tr("Couldn't reach Open Food Facts: %1").arg(reply->errorString())
                                   : tr("Open Food Facts doesn't know that barcode."));
            return;
        }
        const QJsonObject n = p.value(QStringLiteral("nutriments")).toObject();
        auto g = [&n](const char *k) { return n.value(QLatin1String(k)).toDouble(); };
        QString name = p.value(QStringLiteral("product_name")).toString();
        const QString brand = p.value(QStringLiteral("brands")).toString().section(QLatin1Char(','), 0, 0);
        if (!brand.isEmpty())
            name += QStringLiteral(" (%1)").arg(brand);
        const QVariantMap per100{{QStringLiteral("kcal"), g("energy-kcal_100g")}, {QStringLiteral("protein"), g("proteins_100g")},
                                 {QStringLiteral("carbs"), g("carbohydrates_100g")}, {QStringLiteral("fat"), g("fat_100g")},
                                 {QStringLiteral("sat"), g("saturated-fat_100g")}, {QStringLiteral("fiber"), g("fiber_100g")},
                                 {QStringLiteral("sugar"), g("sugars_100g")}, {QStringLiteral("sodium"), g("sodium_100g") * 1000},
                                 {QStringLiteral("gi"), 0.0}};
        emit barcodeFound({{QStringLiteral("name"), name}, {QStringLiteral("per100"), per100},
                           {QStringLiteral("piece"), p.value(QStringLiteral("serving_quantity")).toVariant().toDouble()}});
    });
}

void Nutrition::addFood(const QVariantMap &food)
{
    Food f;
    f.name = food.value(QStringLiteral("name")).toString();
    f.per100 = food.value(QStringLiteral("per100")).toMap();
    f.piece = food.value(QStringLiteral("piece")).toDouble();
    m_foods.prepend(f);
    QJsonArray list = m_data.value(QStringLiteral("foods")).toArray();
    list.append(QJsonObject::fromVariantMap(food));
    m_data[QStringLiteral("foods")] = list;
    touch();
}

void Nutrition::setGoal(const QString &key, const QVariant &value)
{
    QJsonObject g = m_data.value(QStringLiteral("goals")).toObject();
    g[key] = QJsonValue::fromVariant(value);
    m_data[QStringLiteral("goals")] = g;
    touch();
}

void Nutrition::resetData()
{
    m_data = {};
    loadSample();
    touch();
}

// Two weeks of meals from the recipe book, a falling weight, and some of the plan.
void Nutrition::loadSample()
{
    m_data[QStringLiteral("goals")] = QJsonObject{{QStringLiteral("kcal"), 2000}, {QStringLiteral("protein"), 25}, {QStringLiteral("carbs"), 50},
        {QStringLiteral("fat"), 25}, {QStringLiteral("fiber"), 30}, {QStringLiteral("weight"), 70}, {QStringLiteral("aiUrl"), QStringLiteral("http://127.0.0.1:11434")},
        {QStringLiteral("aiModel"), QStringLiteral("llama3.2")}};
    const QStringList breakfasts{QStringLiteral("two scrambled eggs, a slice of sourdough with butter and a flat white"),
                                 QStringLiteral("greek yogurt bowl"), QStringLiteral("a bowl of porridge with a banana and honey"),
                                 QStringLiteral("avocado toast and an orange juice")};
    const QStringList mains{QStringLiteral("chicken caesar salad"), QStringLiteral("spaghetti bolognese"), QStringLiteral("dal with rice"),
                            QStringLiteral("salmon with rice and broccoli"), QStringLiteral("chicken curry with rice"),
                            QStringLiteral("cheeseburger and fries"), QStringLiteral("pasta pesto"), QStringLiteral("steak and potatoes")};
    quint32 seed = 11;
    auto next = [&seed](int n) {
        seed = seed * 1664525u + 1013904223u;
        return int((seed >> 8) % quint32(n));
    };
    QJsonObject days;
    for (int i = 13; i >= 0; --i) {
        const QString day = QDate::currentDate().addDays(-i).toString(Qt::ISODate);
        QJsonArray meals;
        auto add = [&](const QString &type, const QString &time, const QString &text) {
            const QVariantMap u = understand(text);
            meals.append(QJsonObject{{QStringLiteral("type"), type}, {QStringLiteral("time"), time}, {QStringLiteral("text"), text},
                                     {QStringLiteral("recipe"), u.value(QStringLiteral("recipe")).toString()},
                                     {QStringLiteral("source"), tr("the built-in database")},
                                     {QStringLiteral("items"), QJsonArray::fromVariantList(u.value(QStringLiteral("items")).toList())}});
        };
        add(tr("Breakfast"), QStringLiteral("08:%1").arg(10 + next(40)), breakfasts.at(next(breakfasts.size())));
        if (i > 0) {
            add(tr("Lunch"), QStringLiteral("13:%1").arg(10 + next(40)), mains.at(next(mains.size())));
            add(tr("Dinner"), QStringLiteral("19:%1").arg(10 + next(40)), mains.at(next(mains.size())));
            if (next(3) == 0)
                add(tr("Snack"), QStringLiteral("16:30"), QStringLiteral("an apple and a handful of almonds"));
        }
        QJsonObject d{{QStringLiteral("meals"), meals}};
        if (i % 2 == 0)
            d[QStringLiteral("weight")] = std::round((74.2 - (13 - i) * 0.12 + next(5) * 0.1) * 10) / 10;
        days[day] = d;
    }
    m_data[QStringLiteral("days")] = days;
    m_data[QStringLiteral("plan")] = QJsonObject{{slotKey(0, tr("Dinner")), QStringLiteral("Spaghetti bolognese")},
                                                {slotKey(2, tr("Dinner")), QStringLiteral("Salmon with rice and broccoli")},
                                                {slotKey(4, tr("Dinner")), QStringLiteral("Margherita pizza")}};
    save();
}
