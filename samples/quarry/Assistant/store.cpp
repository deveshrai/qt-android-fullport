#include "store.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSqlQuery>
#include <QVariant>

bool Store::open(const QString &file)
{
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("chats"));
    m_db.setDatabaseName(file);
    if (!m_db.open()) return false;
    QSqlQuery q(m_db);
    q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS sessions (id INTEGER PRIMARY KEY, title TEXT NOT NULL, created TEXT NOT NULL)"));
    q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS messages (id INTEGER PRIMARY KEY, session INTEGER NOT NULL, role INTEGER NOT NULL, "
                          "content TEXT NOT NULL, name TEXT NOT NULL DEFAULT '', calls TEXT NOT NULL DEFAULT '[]', meta TEXT NOT NULL DEFAULT '')"));
    return true;
}

qint64 Store::newSession(const QString &title)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO sessions (title, created) VALUES (?, ?)"));
    q.addBindValue(title);
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    q.exec();
    return q.lastInsertId().toLongLong();
}

void Store::remove(qint64 id)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM messages WHERE session = ?"));
    q.addBindValue(id);
    q.exec();
    q.prepare(QStringLiteral("DELETE FROM sessions WHERE id = ?"));
    q.addBindValue(id);
    q.exec();
}

QList<Session> Store::sessions() const
{
    QList<Session> out;
    QSqlQuery q(QStringLiteral("SELECT id, title, created FROM sessions ORDER BY id DESC"), m_db);
    while (q.next())
        out.append({q.value(0).toLongLong(), q.value(1).toString(), QDateTime::fromString(q.value(2).toString(), Qt::ISODate)});
    return out;
}

void Store::add(qint64 session, const Llm::Msg &m, const QString &meta)
{
    static const int roles[] = {9, 0, 1, 2}; // System, User, Assistant, Tool
    // An empty QString() binds as NULL, which the NOT NULL columns refuse.
    const auto text = [](const QString &s) { return s.isNull() ? QString(QLatin1String("")) : s; };
    QJsonArray calls;
    for (const Llm::Call &c : m.calls) calls.append(QJsonObject{{"name", c.name}, {"args", c.args}});
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO messages (session, role, content, name, calls, meta) VALUES (?, ?, ?, ?, ?, ?)"));
    q.addBindValue(session);
    q.addBindValue(roles[int(m.role)]);
    q.addBindValue(text(m.content));
    q.addBindValue(text(m.name));
    q.addBindValue(QString::fromUtf8(QJsonDocument(calls).toJson(QJsonDocument::Compact)));
    q.addBindValue(text(meta));
    q.exec();
}

QList<Kept> Store::messages(qint64 session) const
{
    QList<Kept> out;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT role, content, name, calls, meta FROM messages WHERE session = ? ORDER BY id"));
    q.addBindValue(session);
    q.exec();
    while (q.next()) {
        const int r = q.value(0).toInt();
        Llm::Msg m(r == 0 ? Llm::Role::User : r == 1 ? Llm::Role::Assistant : r == 2 ? Llm::Role::Tool : Llm::Role::System,
                   q.value(1).toString());
        m.name = q.value(2).toString();
        for (const QJsonValue c : QJsonDocument::fromJson(q.value(3).toString().toUtf8()).array())
            m.calls.append({c.toObject().value("name").toString(), c.toObject().value("args").toObject()});
        out.append({m, q.value(4).toString()});
    }
    return out;
}

Settings Settings::load(const QString &file)
{
    Settings s;
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return s;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    s.engine = o.value("engine").toInt(s.engine);
    s.model = o.value("model").toInt(s.model);
    s.serverUrl = o.value("server_url").toString(s.serverUrl);
    s.serverModel = o.value("server_model").toString(s.serverModel);
    s.temperature = o.value("temperature").toDouble(s.temperature);
    s.maxTokens = o.value("max_tokens").toInt(s.maxTokens);
    for (const QJsonValue v : o.value("disabled_tools").toArray()) s.disabledTools << v.toString();
    for (const QJsonValue v : o.value("servers").toArray()) s.servers << v.toString();
    s.projectDir = o.value("project_dir").toString();
    s.projectMode = o.value("project_mode").toBool();
    s.agents = o.value("agents").toBool();
    return s;
}

void Settings::save(const QString &file) const
{
    const QJsonObject o{{"engine", engine}, {"model", model}, {"server_url", serverUrl}, {"server_model", serverModel},
                        {"temperature", temperature}, {"max_tokens", maxTokens},
                        {"disabled_tools", QJsonArray::fromStringList(disabledTools)}, {"servers", QJsonArray::fromStringList(servers)},
                        {"project_dir", projectDir}, {"project_mode", projectMode}, {"agents", agents}};
    QSaveFile f(file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(o).toJson());
        f.commit();
    }
}
