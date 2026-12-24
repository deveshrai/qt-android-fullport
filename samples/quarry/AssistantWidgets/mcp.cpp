#include "mcp.h"

#include "net.h"

#include <QJsonArray>
#include <QJsonDocument>

namespace Mcp {

namespace {
// The JSON-RPC answer in a reply that's JSON or server-sent events.
QJsonValue answer(const QByteArray &text, int id, QString *error, bool *found)
{
    QList<QByteArray> candidates;
    if (text.trimmed().startsWith('{')) {
        candidates << text;
    } else {
        for (const QByteArray &l : text.split('\n'))
            if (l.startsWith("data:")) candidates << l.mid(5).trimmed();
    }
    for (const QByteArray &c : candidates) {
        const QJsonObject v = QJsonDocument::fromJson(c).object();
        if (v.value("id").toInt(-1) != id) continue;
        *found = true;
        if (v.contains("error")) {
            *error = v.value("error").toObject().value("message").toString(QStringLiteral("error"));
            return {};
        }
        return v.value("result");
    }
    *found = false;
    return {};
}
} // namespace

bool canSpawn()
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    return false;
#else
    return true;
#endif
}

QString exposed(const QString &server, const QString &tool)
{
    auto clean = [](const QString &s) {
        QString out;
        for (QChar c : s) out += (c.isLetterOrNumber() && c.unicode() < 128) ? c.toLower() : QLatin1Char('_');
        return out;
    };
    return clean(server) + QStringLiteral("__") + clean(tool);
}

std::unique_ptr<Server> Server::connect(const QString &addressIn, QString *error)
{
    const QString address = addressIn.trimmed();
    auto s = std::make_unique<Server>();
    s->name = s->address = address;
    if (address.startsWith(QLatin1String("http://")) || address.startsWith(QLatin1String("https://"))) {
        const QStringList parts = address.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        s->m_url = parts.value(0);
        s->m_token = parts.value(1).toUtf8();
    } else {
        if (!canSpawn()) {
            *error = QStringLiteral("On this device, MCP servers are reached over HTTP: give an http(s):// address.");
            return nullptr;
        }
        s->m_process = std::make_unique<QProcess>();
#ifdef Q_OS_WIN
        s->m_process->start(QStringLiteral("cmd"), {QStringLiteral("/C"), address});
#else
        s->m_process->start(QStringLiteral("sh"), {QStringLiteral("-c"), address});
#endif
        s->m_process->setReadChannel(QProcess::StandardOutput);
        if (!s->m_process->waitForStarted(10000)) {
            *error = QStringLiteral("Couldn't start %1: %2").arg(address, s->m_process->errorString());
            return nullptr;
        }
    }
    const QJsonValue init = s->request(QStringLiteral("initialize"),
                                       QJsonObject{{"protocolVersion", "2025-06-18"}, {"capabilities", QJsonObject()},
                                                   {"clientInfo", QJsonObject{{"name", "Assistant (Qt sample)"}, {"version", "1.0"}}}},
                                       error);
    if (!error->isEmpty()) return nullptr;
    const QString n = init.toObject().value("serverInfo").toObject().value("name").toString();
    if (!n.isEmpty()) s->name = n;
    s->notify(QStringLiteral("notifications/initialized"));
    const QJsonValue list = s->request(QStringLiteral("tools/list"), {}, error);
    if (!error->isEmpty()) return nullptr;
    for (const QJsonValue tv : list.toObject().value("tools").toArray()) {
        const QJsonObject t = tv.toObject();
        if (t.value("name").toString().isEmpty()) continue;
        s->tools.append({t.value("name").toString(), t.value("description").toString().left(300),
                         t.contains("inputSchema") ? t.value("inputSchema").toObject() : QJsonObject{{"type", "object"}}});
    }
    return s;
}

Server::~Server()
{
    if (m_process) {
        m_process->kill();
        m_process->waitForFinished(2000);
    }
}

QJsonValue Server::send(const QJsonObject &body, int id, QString *error)
{
    const QByteArray json = QJsonDocument(body).toJson(QJsonDocument::Compact);
    if (!m_process) {
        Net::Headers h = {{"Content-Type", "application/json"}, {"Accept", "application/json, text/event-stream"}};
        if (!m_token.isEmpty()) h.append({"Authorization", "Bearer " + m_token});
        if (!m_session.isEmpty()) h.append({"Mcp-Session-Id", m_session});
        const Net::Result r = Net::request("POST", QUrl(m_url), json, h, 60000);
        for (const auto &[k, v] : r.headers)
            if (k.compare("mcp-session-id", Qt::CaseInsensitive) == 0) m_session = v;
        if (id < 0) return {};
        if (!r.ok()) { *error = QStringLiteral("%1: %2").arg(m_url, r.reason()); return {}; }
        bool found = false;
        const QJsonValue v = answer(r.body, id, error, &found);
        if (!found) *error = QStringLiteral("The server's answer had no result.");
        return v;
    }
    m_process->write(json + '\n');
    m_process->waitForBytesWritten(5000);
    if (id < 0) return {};
    for (;;) {
        while (!m_process->canReadLine()) {
            if (m_process->state() != QProcess::Running || !m_process->waitForReadyRead(60000)) {
                *error = QStringLiteral("The server stopped.");
                return {};
            }
        }
        bool found = false;
        const QJsonValue v = answer(m_process->readLine().trimmed(), id, error, &found);
        if (found) return v;
    }
}

QJsonValue Server::request(const QString &method, const QJsonObject &params, QString *error)
{
    const int id = ++m_next;
    return send(QJsonObject{{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}}, id, error);
}

bool Server::notify(const QString &method)
{
    QString error;
    send(QJsonObject{{"jsonrpc", "2.0"}, {"method", method}}, -1, &error);
    return error.isEmpty();
}

QString Server::call(const QString &tool, const QJsonObject &args, bool *ok)
{
    QString error;
    const QJsonObject r = request(QStringLiteral("tools/call"), QJsonObject{{"name", tool}, {"arguments", args}}, &error).toObject();
    if (!error.isEmpty()) { *ok = false; return error; }
    QStringList text;
    for (const QJsonValue c : r.value("content").toArray()) {
        const QJsonObject o = c.toObject();
        text << (o.contains("text") ? o.value("text").toString() : QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact)));
    }
    *ok = !r.value("isError").toBool();
    return text.join(QLatin1Char('\n'));
}

} // namespace Mcp
