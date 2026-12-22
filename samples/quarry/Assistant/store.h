// Chats, kept in SQLite (Qt SQL), and the settings, in settings.json beside them.
#pragma once

#include "agent.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QStringList>

struct Session
{
    qint64 id = 0;
    QString title;
    QDateTime created;
};

class Store
{
public:
    bool open(const QString &file);
    qint64 newSession(const QString &title);
    void remove(qint64 id);
    QList<Session> sessions() const; // newest first
    void add(qint64 session, const Llm::Msg &m, const QString &meta);
    QList<Kept> messages(qint64 session) const;

private:
    QSqlDatabase m_db;
};

struct Settings
{
    int engine = 0;     // 0 built in, 1 Ollama, 2 an OpenAI-compatible server
    int model = 0;      // the built-in engine's model: an index into the catalogue
    QString serverUrl = QStringLiteral("http://127.0.0.1:11434");
    QString serverModel = QStringLiteral("llama3.2");
    double temperature = 0.7;
    int maxTokens = 1024;
    QStringList disabledTools, servers;
    QString projectDir;
    bool projectMode = false;
    bool agents = false;

    static Settings load(const QString &file);
    void save(const QString &file) const;
};
