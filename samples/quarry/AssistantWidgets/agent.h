// A turn of the conversation, on the worker thread: the model answers, calling tools as it
// needs (up to six rounds), and everything it does is signalled to the window as it
// happens. With "plan, do, review", three roles take turns: a planner, the assistant, a
// reviewer. The worker also keeps the loaded model and the MCP servers.
#pragma once

#include "llm.h"
#include "mcp.h"

#include <QObject>

#include <atomic>
#include <memory>
#include <vector>

struct Kept
{
    Llm::Msg msg;
    QString meta; // "who|model · n tokens · speed", or "error"
};

struct ServerInfo
{
    QString name, address;
    QList<Llm::ToolSpec> tools;
};

struct Job
{
    int engine = 0;                 // 0 built in, 1 Ollama, 2 OpenAI-compatible
    QString modelPath, modelName;   // the built-in engine's (empty: none downloaded)
    QString serverUrl, serverModel;
    QList<Llm::Msg> history;
    QList<Llm::ToolSpec> tools;
    QString project;                // the project folder, in project assistant mode
    bool agents = false;
    Llm::Opts opts;
};

class Worker : public QObject
{
    Q_OBJECT
public:
    std::atomic<bool> stop{false};

public slots:
    void run(const Job &job);
    void addServer(const QString &address);
    void removeServer(const QString &address);

signals:
    void speaker(const QString &who);
    void text(const QString &soFar);
    void call(const QString &name, const QJsonObject &args);
    void result(const QString &name, const QString &text);
    void note(const QString &note);
    void finished(const QList<Kept> &kept);
    void failed(const QString &error);
    void serversChanged(const QList<ServerInfo> &servers, const QString &message);

private:
    Llm::Reply generate(const Job &job, const QList<Llm::Msg> &msgs, const QList<Llm::ToolSpec> &tools, QString *error);
    QString callTool(const Job &job, const Llm::Call &c);
    QString meta(const Job &job, const QString &who, const Llm::Reply &r) const;
    QList<Kept> turn(const Job &job, const QString &who, QList<Llm::Msg> msgs, const QList<Llm::ToolSpec> &tools, QString *error);
    QList<Kept> three(const Job &job, QString *error);
    void announceServers(const QString &message);

    std::unique_ptr<Llm::Local> m_local;
    std::vector<std::unique_ptr<Mcp::Server>> m_servers;
};

Q_DECLARE_METATYPE(Job)
Q_DECLARE_METATYPE(QList<Kept>)
Q_DECLARE_METATYPE(QList<ServerInfo>)
