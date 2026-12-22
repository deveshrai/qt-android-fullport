#include "store.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

static const char *const kColors[] = {"#6366f1", "#0ea5e9", "#10b981", "#f59e0b", "#ec4899", "#8b5cf6"};

static qint64 now() { return QDateTime::currentMSecsSinceEpoch(); }

static QString initials(const QString &name)
{
    QString out;
    for (const QString &w : name.split(QLatin1Char(' '), Qt::SkipEmptyParts))
        if (out.size() < 2)
            out += w.at(0).toUpper();
    return out.isEmpty() ? QStringLiteral("?") : out;
}

Store::Store(QObject *parent)
    : QObject(parent)
{
    QSettings settings;
    m_device = settings.value(QStringLiteral("device")).toString();
    if (m_device.isEmpty()) {
        m_device = QString::number(QRandomGenerator::global()->generate64(), 36).left(8);
        settings.setValue(QStringLiteral("device"), m_device);
    }
    m_me = settings.value(QStringLiteral("me"), tr("You")).toString();
    m_folder = settings.value(QStringLiteral("folder"),
                              QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                                  + QStringLiteral("/Boards")).toString();
    const bool fresh = !QFileInfo::exists(m_folder);
    QDir().mkpath(m_folder);
    loadAll();
    if (fresh && m_boards.isEmpty()) {
        // Sample boards, so there is something to try.
        const QString web = newBoard(tr("Website relaunch"), 1);
        QJsonObject &b = *find(web);
        auto named = [this](const QString &name, const char *color) {
            return QJsonObject{{"id", newId()}, {"name", name}, {"color", QString::fromLatin1(color)},
                               {"stamp", stamp()}, {"deleted", false}};
        };
        const QJsonArray members = {named(m_me, "#0ea5e9"), named(QStringLiteral("Lee Park"), "#f59e0b"),
                                    named(QStringLiteral("Jonas Weber"), "#10b981")};
        const QJsonArray labels = {named(QStringLiteral("Design"), "#ec4899"), named(QStringLiteral("Backend"), "#6366f1"),
                                   named(QStringLiteral("Docs"), "#10b981"), named(QStringLiteral("Bug"), "#ef4444")};
        b[QStringLiteral("members")] = members;
        b[QStringLiteral("labels")] = labels;
        QJsonArray cols = b[QStringLiteral("columns")].toArray();
        QJsonObject review = cols[2].toObject();
        review[QStringLiteral("wip")] = 3;
        cols[2] = review;
        b[QStringLiteral("columns")] = cols;
        struct Sample { int col; const char *title; const char *notes; QList<int> labels; int who; int due; QList<QPair<const char *, bool>> checks; };
        const QList<Sample> samples = {
            {0, "Pricing page copy", "Three tiers, annual toggle. Check the numbers with finance.", {2}, 1, 9, {}},
            {0, "Cookie banner", "", {0, 1}, -1, 0, {}},
            {0, "Newsletter sign-up in the footer", "", {0}, 2, 0, {}},
            {1, "Design the onboarding screens", "Welcome, sign in, first board. Mobile first.", {0}, 0, 3,
             {{"Sketch the flows", true}, {"High-fidelity mockups", true}, {"Prototype for testing", false}, {"Hand off to dev", false}}},
            {1, "Checkout API", "Stripe payment intents; webhooks for refunds.", {1}, 2, 5,
             {{"Create intents", true}, {"Webhooks", true}, {"Refunds", false}, {"Tests", false}}},
            {1, "Search results are slow", "p95 is 1.8 s on /search. Add an index on products(name).", {1, 3}, 0, -1, {}},
            {2, "Release notes for 2.0", "", {2}, 1, 1, {{"Collect changes", true}, {"Draft", false}}},
            {2, "Accessibility review", "Contrast, focus order, screen reader labels.", {0}, 0, 6, {}},
            {3, "Set up CI", "", {1}, 2, -6, {{"Build", true}, {"Test", true}, {"Deploy previews", true}}},
            {3, "Brand colours", "", {0}, 1, -10, {}},
        };
        QJsonArray cards;
        for (int i = 0; i < samples.size(); ++i) {
            const Sample &s = samples[i];
            QJsonArray cardLabels, checks;
            for (int l : s.labels)
                cardLabels.append(labels[l].toObject()[QStringLiteral("id")]);
            for (const auto &[text, done] : s.checks)
                checks.append(QJsonObject{{"id", newId()}, {"text", QString::fromUtf8(text)}, {"done", done}});
            cards.append(QJsonObject{
                {"id", newId()}, {"column", cols[s.col].toObject()[QStringLiteral("id")]}, {"order", double(i)},
                {"title", QString::fromUtf8(s.title)}, {"notes", QString::fromUtf8(s.notes)}, {"labels", cardLabels},
                {"person", s.who >= 0 ? members[s.who].toObject()[QStringLiteral("id")].toString() : QString()},
                {"due", s.due ? QDate::currentDate().addDays(s.due).toString(Qt::ISODate) : QString()},
                {"checks", checks}, {"created", now()}, {"created_by", m_me}, {"stamp", stamp()}, {"deleted", false}});
        }
        b[QStringLiteral("cards")] = cards;
        save(web);

        const QString home = newBoard(tr("Home"), 0);
        for (const char *title : {"Book the boiler service", "Paint the hallway", "Sort the garage"})
            addCard(home, board(home)[QStringLiteral("columns")].toList().first().toMap()[QStringLiteral("id")].toString(),
                    QString::fromUtf8(title));
    }
    m_poll.setInterval(3000);
    connect(&m_poll, &QTimer::timeout, this, &Store::poll);
    m_poll.start();
}

void Store::setMe(const QString &me)
{
    if (me == m_me)
        return;
    m_me = me;
    QSettings().setValue(QStringLiteral("me"), me);
    emit settingsChanged();
    bump();
}

QJsonObject Store::stamp() const
{
    return {{"updated", double(now())}, {"by", m_device}};
}

QString Store::newId() const
{
    static int n = 0;
    return QString::number(now(), 16) + QString::number(n++, 16) + m_device.left(6);
}

QString Store::path(const QString &id) const
{
    return m_folder + QLatin1Char('/') + id + QStringLiteral(".json");
}

QJsonObject *Store::find(const QString &id)
{
    auto it = m_boards.find(id);
    return it == m_boards.end() ? nullptr : &it.value();
}

void Store::bump()
{
    ++m_revision;
    emit changed();
}

static QJsonObject readJson(const QString &file)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

void Store::loadAll()
{
    m_boards.clear();
    m_stamps.clear();
    const QFileInfoList files = QDir(m_folder).entryInfoList({QStringLiteral("*.json")}, QDir::Files);
    for (const QFileInfo &fi : files) {
        const QJsonObject b = readJson(fi.filePath());
        if (b.contains(QStringLiteral("id"))) {
            m_boards.insert(b[QStringLiteral("id")].toString(), b);
            m_stamps.insert(fi.filePath(), fi.lastModified());
        }
    }
    bump();
}

static bool newer(const QJsonObject &a, const QJsonObject &b)
{
    const QJsonObject sa = a[QStringLiteral("stamp")].toObject(), sb = b[QStringLiteral("stamp")].toObject();
    const double ua = sa[QStringLiteral("updated")].toDouble(), ub = sb[QStringLiteral("updated")].toDouble();
    return ua != ub ? ua > ub : sa[QStringLiteral("by")].toString() > sb[QStringLiteral("by")].toString();
}

// Two copies of a board: item by item, the newer one (deletions included).
QJsonObject Store::merge(const QJsonObject &mine, const QJsonObject &theirs)
{
    if (theirs.isEmpty())
        return mine;
    QJsonObject out = newer(theirs, mine) ? theirs : mine; // name, colour
    for (const char *key : {"columns", "cards", "members", "labels"}) {
        const QString k = QString::fromLatin1(key);
        QHash<QString, QJsonObject> items;
        QStringList order;
        for (const QJsonArray &list : {mine[k].toArray(), theirs[k].toArray()}) {
            for (const QJsonValue &v : list) {
                const QJsonObject item = v.toObject();
                const QString id = item[QStringLiteral("id")].toString();
                if (!items.contains(id)) {
                    items.insert(id, item);
                    order.append(id);
                } else if (newer(item, items[id])) {
                    items[id] = item;
                }
            }
        }
        QJsonArray merged;
        for (const QString &id : std::as_const(order))
            merged.append(items[id]);
        out[k] = merged;
    }
    return out;
}

void Store::save(const QString &id)
{
    QJsonObject *b = find(id);
    if (!b)
        return;
    const QString file = path(id);
    *b = merge(*b, readJson(file)); // someone else's changes since we last read it
    QFile f(file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(*b).toJson(QJsonDocument::Indented));
        f.close();
        m_stamps.insert(file, QFileInfo(file).lastModified());
    }
    bump();
}

void Store::poll()
{
    bool any = false;
    QSet<QString> seen;
    const QFileInfoList files = QDir(m_folder).entryInfoList({QStringLiteral("*.json")}, QDir::Files);
    for (const QFileInfo &fi : files) {
        seen.insert(fi.filePath());
        if (m_stamps.value(fi.filePath()) == fi.lastModified())
            continue;
        const QJsonObject theirs = readJson(fi.filePath());
        const QString id = theirs[QStringLiteral("id")].toString();
        if (id.isEmpty())
            continue;
        m_boards[id] = merge(m_boards.value(id), theirs);
        m_stamps.insert(fi.filePath(), fi.lastModified());
        any = true;
    }
    for (auto it = m_boards.begin(); it != m_boards.end();) {
        if (!seen.contains(path(it.key()))) { // removed on another device
            it = m_boards.erase(it);
            any = true;
        } else {
            ++it;
        }
    }
    if (any)
        bump();
}

static QList<QJsonObject> alive(const QJsonArray &list)
{
    QList<QJsonObject> out;
    for (const QJsonValue &v : list)
        if (!v.toObject()[QStringLiteral("deleted")].toBool())
            out.append(v.toObject());
    std::stable_sort(out.begin(), out.end(), [](const QJsonObject &a, const QJsonObject &b) {
        return a[QStringLiteral("order")].toDouble() < b[QStringLiteral("order")].toDouble();
    });
    return out;
}

QVariantList Store::boards() const
{
    QVariantList out;
    QList<QJsonObject> list = m_boards.values();
    std::sort(list.begin(), list.end(), [](const QJsonObject &a, const QJsonObject &b) {
        return a[QStringLiteral("name")].toString().localeAwareCompare(b[QStringLiteral("name")].toString()) < 0;
    });
    for (const QJsonObject &b : std::as_const(list)) {
        QStringList summary;
        int cards = 0;
        const QList<QJsonObject> columns = alive(b[QStringLiteral("columns")].toArray());
        const QList<QJsonObject> allCards = alive(b[QStringLiteral("cards")].toArray());
        for (const QJsonObject &c : columns) {
            const int n = int(std::count_if(allCards.begin(), allCards.end(), [&](const QJsonObject &card) {
                return card[QStringLiteral("column")] == c[QStringLiteral("id")];
            }));
            cards += n;
            summary << QStringLiteral("%1 %2").arg(n).arg(c[QStringLiteral("name")].toString());
        }
        out.append(QVariantMap{{"id", b[QStringLiteral("id")].toString()}, {"name", b[QStringLiteral("name")].toString()},
                               {"color", b[QStringLiteral("color")].toString()}, {"cards", cards},
                               {"summary", summary.join(QStringLiteral(" · "))}});
    }
    return out;
}

static QVariantMap cardView(const QJsonObject &card, const QHash<QString, QJsonObject> &members,
                            const QHash<QString, QJsonObject> &labels)
{
    QVariantList cardLabels;
    QVariantList labelIds;
    for (const QJsonValue &l : card[QStringLiteral("labels")].toArray()) {
        const QJsonObject label = labels.value(l.toString());
        if (label.isEmpty() || label[QStringLiteral("deleted")].toBool())
            continue;
        labelIds << l.toString();
        cardLabels << QVariantMap{{"id", l.toString()}, {"name", label[QStringLiteral("name")].toString()},
                                  {"color", label[QStringLiteral("color")].toString()}};
    }
    const QJsonObject person = members.value(card[QStringLiteral("person")].toString());
    QVariantList checks;
    int done = 0;
    for (const QJsonValue &v : card[QStringLiteral("checks")].toArray()) {
        const QJsonObject c = v.toObject();
        done += c[QStringLiteral("done")].toBool();
        checks << c.toVariantMap();
    }
    const QString due = card[QStringLiteral("due")].toString();
    QString dueState;
    if (!due.isEmpty()) {
        const qint64 days = QDate::currentDate().daysTo(QDate::fromString(due, Qt::ISODate));
        dueState = days < 0 ? QStringLiteral("late") : days <= 2 ? QStringLiteral("soon") : QString();
    }
    return {{"id", card[QStringLiteral("id")].toString()}, {"column", card[QStringLiteral("column")].toString()},
            {"title", card[QStringLiteral("title")].toString()}, {"notes", card[QStringLiteral("notes")].toString()},
            {"labels", cardLabels}, {"labelIds", labelIds},
            {"personId", person.isEmpty() ? QString() : person[QStringLiteral("id")].toString()},
            {"personName", person[QStringLiteral("name")].toString()},
            {"personColor", person[QStringLiteral("color")].toString()},
            {"personInitials", person.isEmpty() ? QString() : initials(person[QStringLiteral("name")].toString())},
            {"due", due}, {"dueState", dueState}, {"checks", checks},
            {"checksDone", done}, {"checksTotal", checks.size()}};
}

QVariantMap Store::board(const QString &id) const
{
    const QJsonObject b = m_boards.value(id);
    if (b.isEmpty())
        return {};
    QHash<QString, QJsonObject> members, labels;
    QVariantList memberList, labelList;
    for (const QJsonObject &m : alive(b[QStringLiteral("members")].toArray())) {
        members.insert(m[QStringLiteral("id")].toString(), m);
        memberList << QVariantMap{{"id", m[QStringLiteral("id")].toString()}, {"name", m[QStringLiteral("name")].toString()},
                                  {"color", m[QStringLiteral("color")].toString()},
                                  {"initials", initials(m[QStringLiteral("name")].toString())}};
    }
    for (const QJsonObject &l : alive(b[QStringLiteral("labels")].toArray())) {
        labels.insert(l[QStringLiteral("id")].toString(), l);
        labelList << QVariantMap{{"id", l[QStringLiteral("id")].toString()}, {"name", l[QStringLiteral("name")].toString()},
                                 {"color", l[QStringLiteral("color")].toString()}};
    }
    const QList<QJsonObject> cards = alive(b[QStringLiteral("cards")].toArray());
    const QList<QJsonObject> columnList = alive(b[QStringLiteral("columns")].toArray());
    QVariantList columns;
    for (const QJsonObject &c : columnList) {
        const bool done = c[QStringLiteral("id")] == columnList.last()[QStringLiteral("id")];
        QVariantList columnCards;
        for (const QJsonObject &card : cards) {
            if (card[QStringLiteral("column")] != c[QStringLiteral("id")])
                continue;
            QVariantMap view = cardView(card, members, labels);
            if (done) // finished work isn't late
                view[QStringLiteral("dueState")] = QString();
            columnCards << view;
        }
        columns << QVariantMap{{"id", c[QStringLiteral("id")].toString()}, {"name", c[QStringLiteral("name")].toString()},
                               {"wip", c[QStringLiteral("wip")].toInt()}, {"cards", columnCards}};
    }
    return {{"id", id}, {"name", b[QStringLiteral("name")].toString()}, {"color", b[QStringLiteral("color")].toString()},
            {"columns", columns}, {"members", memberList}, {"labels", labelList}};
}

QString Store::newBoard(const QString &name, int templateIndex)
{
    static const QList<QStringList> templates = {
        {QObject::tr("To do"), QObject::tr("Doing"), QObject::tr("Done")},
        {QObject::tr("Backlog"), QObject::tr("In progress"), QObject::tr("Review"), QObject::tr("Done")},
        {QObject::tr("Ideas"), QObject::tr("Writing"), QObject::tr("Editing"), QObject::tr("Published")},
        {}};
    const QString id = newId();
    QJsonArray columns;
    const QStringList names = templates.value(templateIndex);
    for (int i = 0; i < names.size(); ++i)
        columns.append(QJsonObject{{"id", newId()}, {"name", names[i]}, {"wip", 0}, {"order", double(i)},
                                   {"stamp", stamp()}, {"deleted", false}});
    m_boards.insert(id, QJsonObject{{"format", 1}, {"id", id}, {"name", name.trimmed().isEmpty() ? tr("New board") : name.trimmed()},
                                    {"color", QString::fromLatin1(kColors[m_boards.size() % 6])}, {"stamp", stamp()},
                                    {"columns", columns}, {"cards", QJsonArray()},
                                    {"members", QJsonArray{QJsonObject{{"id", newId()}, {"name", m_me}, {"color", "#0ea5e9"},
                                                                       {"stamp", stamp()}, {"deleted", false}}}},
                                    {"labels", QJsonArray()}});
    save(id);
    return id;
}

void Store::deleteBoard(const QString &id)
{
    QFile::remove(path(id));
    m_stamps.remove(path(id));
    m_boards.remove(id);
    bump();
}

void Store::renameBoard(const QString &id, const QString &name)
{
    if (QJsonObject *b = find(id); b && !name.trimmed().isEmpty()) {
        (*b)[QStringLiteral("name")] = name.trimmed();
        (*b)[QStringLiteral("stamp")] = stamp();
        save(id);
    }
}

// Applies f to one item of a board's list and stamps it.
template<typename F>
static bool editItem(QJsonObject &board, const char *list, const QString &id, const QJsonObject &stamp, F f)
{
    QJsonArray items = board[QString::fromLatin1(list)].toArray();
    for (int i = 0; i < items.size(); ++i) {
        QJsonObject item = items[i].toObject();
        if (item[QStringLiteral("id")].toString() != id)
            continue;
        f(item);
        item[QStringLiteral("stamp")] = stamp;
        items[i] = item;
        board[QString::fromLatin1(list)] = items;
        return true;
    }
    return false;
}

QString Store::addCard(const QString &boardId, const QString &columnId, const QString &title)
{
    QJsonObject *b = find(boardId);
    if (!b || title.trimmed().isEmpty())
        return {};
    double last = 0;
    for (const QJsonObject &c : alive((*b)[QStringLiteral("cards")].toArray()))
        if (c[QStringLiteral("column")].toString() == columnId)
            last = std::max(last, c[QStringLiteral("order")].toDouble());
    const QString id = newId();
    QJsonArray cards = (*b)[QStringLiteral("cards")].toArray();
    cards.append(QJsonObject{{"id", id}, {"column", columnId}, {"order", last + 1}, {"title", title.trimmed()},
                             {"notes", QString()}, {"labels", QJsonArray()}, {"person", QString()}, {"due", QString()},
                             {"checks", QJsonArray()}, {"created", double(now())}, {"created_by", m_me},
                             {"stamp", stamp()}, {"deleted", false}});
    (*b)[QStringLiteral("cards")] = cards;
    save(boardId);
    return id;
}

void Store::updateCard(const QString &boardId, const QString &cardId, const QVariantMap &fields)
{
    QJsonObject *b = find(boardId);
    if (!b)
        return;
    editItem(*b, "cards", cardId, stamp(), [&](QJsonObject &card) {
        for (auto it = fields.cbegin(); it != fields.cend(); ++it)
            card[it.key()] = QJsonValue::fromVariant(it.value());
    });
    save(boardId);
}

void Store::moveCard(const QString &boardId, const QString &cardId, const QString &columnId, int index)
{
    QJsonObject *b = find(boardId);
    if (!b)
        return;
    // Its order goes between its new neighbours', so only this card changes.
    QList<double> orders;
    for (const QJsonObject &c : alive((*b)[QStringLiteral("cards")].toArray()))
        if (c[QStringLiteral("column")].toString() == columnId && c[QStringLiteral("id")].toString() != cardId)
            orders << c[QStringLiteral("order")].toDouble();
    index = qBound(0, index, int(orders.size()));
    double order;
    if (orders.isEmpty())
        order = 0;
    else if (index == 0)
        order = orders.first() - 1;
    else if (index == orders.size())
        order = orders.last() + 1;
    else
        order = (orders[index - 1] + orders[index]) / 2;
    editItem(*b, "cards", cardId, stamp(), [&](QJsonObject &card) {
        card[QStringLiteral("column")] = columnId;
        card[QStringLiteral("order")] = order;
    });
    save(boardId);
}

void Store::moveCardToNextColumn(const QString &boardId, const QString &cardId, int step)
{
    const QVariantMap b = board(boardId);
    const QVariantList columns = b[QStringLiteral("columns")].toList();
    for (int i = 0; i < columns.size(); ++i) {
        for (const QVariant &c : columns[i].toMap()[QStringLiteral("cards")].toList()) {
            if (c.toMap()[QStringLiteral("id")].toString() != cardId)
                continue;
            const int to = i + step;
            if (to >= 0 && to < columns.size())
                moveCard(boardId, cardId, columns[to].toMap()[QStringLiteral("id")].toString(), 1 << 20);
            return;
        }
    }
}

void Store::deleteCard(const QString &boardId, const QString &cardId)
{
    if (QJsonObject *b = find(boardId)) {
        editItem(*b, "cards", cardId, stamp(), [](QJsonObject &card) { card[QStringLiteral("deleted")] = true; });
        save(boardId);
    }
}

QString Store::addColumn(const QString &boardId, const QString &name)
{
    QJsonObject *b = find(boardId);
    if (!b)
        return {};
    double last = -1;
    for (const QJsonObject &c : alive((*b)[QStringLiteral("columns")].toArray()))
        last = std::max(last, c[QStringLiteral("order")].toDouble());
    const QString id = newId();
    QJsonArray columns = (*b)[QStringLiteral("columns")].toArray();
    columns.append(QJsonObject{{"id", id}, {"name", name.trimmed().isEmpty() ? tr("New column") : name.trimmed()},
                               {"wip", 0}, {"order", last + 1}, {"stamp", stamp()}, {"deleted", false}});
    (*b)[QStringLiteral("columns")] = columns;
    save(boardId);
    return id;
}

void Store::updateColumn(const QString &boardId, const QString &columnId, const QString &name, int wip)
{
    if (QJsonObject *b = find(boardId)) {
        editItem(*b, "columns", columnId, stamp(), [&](QJsonObject &c) {
            if (!name.trimmed().isEmpty())
                c[QStringLiteral("name")] = name.trimmed();
            c[QStringLiteral("wip")] = qMax(0, wip);
        });
        save(boardId);
    }
}

void Store::moveColumn(const QString &boardId, const QString &columnId, int step)
{
    QJsonObject *b = find(boardId);
    if (!b)
        return;
    const QList<QJsonObject> columns = alive((*b)[QStringLiteral("columns")].toArray());
    for (int i = 0; i < columns.size(); ++i) {
        if (columns[i][QStringLiteral("id")].toString() != columnId)
            continue;
        const int j = i + step;
        if (j < 0 || j >= columns.size())
            return;
        const double a = columns[i][QStringLiteral("order")].toDouble(), o = columns[j][QStringLiteral("order")].toDouble();
        const QJsonObject s = stamp();
        editItem(*b, "columns", columnId, s, [&](QJsonObject &c) { c[QStringLiteral("order")] = o; });
        editItem(*b, "columns", columns[j][QStringLiteral("id")].toString(), s, [&](QJsonObject &c) { c[QStringLiteral("order")] = a; });
        save(boardId);
        return;
    }
}

void Store::deleteColumn(const QString &boardId, const QString &columnId)
{
    if (QJsonObject *b = find(boardId)) {
        editItem(*b, "columns", columnId, stamp(), [](QJsonObject &c) { c[QStringLiteral("deleted")] = true; });
        for (const QJsonObject &card : alive((*b)[QStringLiteral("cards")].toArray()))
            if (card[QStringLiteral("column")].toString() == columnId)
                editItem(*b, "cards", card[QStringLiteral("id")].toString(), stamp(),
                         [](QJsonObject &c) { c[QStringLiteral("deleted")] = true; });
        save(boardId);
    }
}

QString Store::memberIdForMe(const QString &boardId) const
{
    for (const QJsonObject &m : alive(m_boards.value(boardId)[QStringLiteral("members")].toArray()))
        if (m[QStringLiteral("name")].toString().compare(m_me, Qt::CaseInsensitive) == 0)
            return m[QStringLiteral("id")].toString();
    return {};
}

QVariantList Store::myWork() const
{
    // Every card I'm on, except in each board's last column (done), by when it's due.
    const QStringList groups = {tr("Overdue"), tr("Today"), tr("This week"), tr("Later"), tr("No date")};
    QList<QVariantList> grouped(groups.size());
    const QDate today = QDate::currentDate();
    for (const QVariant &bv : boards()) {
        const QString boardId = bv.toMap()[QStringLiteral("id")].toString();
        const QString mine = memberIdForMe(boardId);
        const QVariantMap b = board(boardId);
        const QVariantList columns = b[QStringLiteral("columns")].toList();
        for (int i = 0; i + 1 < columns.size(); ++i) {
            const QVariantMap column = columns[i].toMap();
            for (const QVariant &cv : column[QStringLiteral("cards")].toList()) {
                QVariantMap card = cv.toMap();
                if (mine.isEmpty() || card[QStringLiteral("personId")].toString() != mine)
                    continue;
                card[QStringLiteral("boardId")] = boardId;
                card[QStringLiteral("boardName")] = b[QStringLiteral("name")];
                card[QStringLiteral("boardColor")] = b[QStringLiteral("color")];
                card[QStringLiteral("columnName")] = column[QStringLiteral("name")];
                const QDate due = QDate::fromString(card[QStringLiteral("due")].toString(), Qt::ISODate);
                const int g = !due.isValid() ? 4 : due < today ? 0 : due == today ? 1 : today.daysTo(due) <= 7 ? 2 : 3;
                grouped[g] << card;
            }
        }
    }
    QVariantList out;
    for (int g = 0; g < groups.size(); ++g)
        if (!grouped[g].isEmpty())
            out << QVariantMap{{"group", groups[g]}, {"cards", grouped[g]}};
    return out;
}

QString Store::exportMarkdown(const QString &boardId)
{
    const QVariantMap b = board(boardId);
    if (b.isEmpty())
        return {};
    QString md = QStringLiteral("# %1\n").arg(b[QStringLiteral("name")].toString());
    for (const QVariant &cv : b[QStringLiteral("columns")].toList()) {
        const QVariantMap column = cv.toMap();
        md += QStringLiteral("\n## %1\n\n").arg(column[QStringLiteral("name")].toString());
        for (const QVariant &v : column[QStringLiteral("cards")].toList()) {
            const QVariantMap card = v.toMap();
            QStringList extra;
            if (!card[QStringLiteral("personName")].toString().isEmpty())
                extra << card[QStringLiteral("personName")].toString();
            if (!card[QStringLiteral("due")].toString().isEmpty())
                extra << tr("due %1").arg(card[QStringLiteral("due")].toString());
            md += QStringLiteral("- **%1**%2\n").arg(card[QStringLiteral("title")].toString(),
                                                    extra.isEmpty() ? QString() : QStringLiteral(" (") + extra.join(QStringLiteral(", ")) + QLatin1Char(')'));
            for (const QVariant &c : card[QStringLiteral("checks")].toList())
                md += QStringLiteral("  - [%1] %2\n").arg(c.toMap()[QStringLiteral("done")].toBool() ? QLatin1Char('x') : QLatin1Char(' '))
                          .arg(c.toMap()[QStringLiteral("text")].toString());
        }
    }
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/Exports");
    QDir().mkpath(dir);
    const QString file = dir + QLatin1Char('/') + b[QStringLiteral("name")].toString() + QStringLiteral(".md");
    QFile f(file);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return {};
    f.write(md.toUtf8());
    return file;
}

void Store::chooseFolder(const QUrl &folder)
{
    const QString dir = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    if (dir.isEmpty() || dir == m_folder)
        return;
    // The boards come along to the new folder (merged with any already there).
    const QHash<QString, QJsonObject> boards = m_boards;
    m_folder = dir;
    QSettings().setValue(QStringLiteral("folder"), dir);
    loadAll();
    for (auto it = boards.cbegin(); it != boards.cend(); ++it) {
        m_boards[it.key()] = merge(it.value(), m_boards.value(it.key()));
        save(it.key());
    }
    emit settingsChanged();
}
