// Model Context Protocol servers: their tools become the model's. Over HTTP (Streamable
// HTTP) everywhere, and over a command's standard input and output on desktops
// (`npx -y @modelcontextprotocol/server-filesystem ~/notes`). A server is used only on the
// worker thread that connected it.
#pragma once

#include "llm.h"

#include <QProcess>

#include <memory>

namespace Mcp {

class Server
{
public:
    // Connects: `http(s)://…/mcp [token]`, or a command to start. Null, with `error` set,
    // if it can't.
    static std::unique_ptr<Server> connect(const QString &address, QString *error);
    ~Server();

    QString name, address;
    QList<Llm::ToolSpec> tools; // under their own names
    // Calls a tool: its text content; `ok` false when the server says it failed.
    QString call(const QString &tool, const QJsonObject &args, bool *ok);

private:
    QJsonValue request(const QString &method, const QJsonObject &params, QString *error);
    bool notify(const QString &method);
    QJsonValue send(const QJsonObject &body, int id, QString *error);

    QString m_url;
    QByteArray m_token, m_session;
    std::unique_ptr<QProcess> m_process;
    int m_next = 0;
};

// The name a server's tool goes by for the model: "server__tool", letters and digits only.
QString exposed(const QString &server, const QString &tool);
// Whether this system lets an app start other programs (not Android or iOS).
bool canSpawn();

} // namespace Mcp
