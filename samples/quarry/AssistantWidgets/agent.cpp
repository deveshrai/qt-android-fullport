#include "agent.h"

#include "tools.h"

#include <QJsonDocument>

namespace {
QString compact(const QJsonObject &o) { return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact)); }

// A tool's result as the model gets it: at most 4,000 characters. A whole file list or web
// page would fill a small model's prompt, and on a CPU every character costs time.
QString shorten(const QString &r)
{
    if (r.size() <= 4000) return r;
    return r.left(4000) + QStringLiteral("\n… (%1 more characters not shown)").arg(r.size() - 4000);
}
} // namespace

Llm::Reply Worker::generate(const Job &job, const QList<Llm::Msg> &msgs, const QList<Llm::ToolSpec> &tools, QString *error)
{
    auto onText = [this](const QString &t) { emit text(t); };
    switch (job.engine) {
    case 0:
        if (job.modelPath.isEmpty()) {
            *error = tr("Download a model first (the Model tab).");
            return {};
        }
        if (!m_local || m_local->name() != job.modelName) {
            emit note(tr("Loading %1…").arg(job.modelName));
            m_local.reset();
            auto local = std::make_unique<Llm::Local>();
            const QString e = local->load(job.modelPath, job.modelName);
            if (!e.isEmpty()) {
                *error = e;
                return {};
            }
            m_local = std::move(local);
            emit note(QString());
        }
        return m_local->generate(msgs, tools, job.opts, stop, onText, error);
    case 1:
        return Llm::ollama(job.serverUrl, job.serverModel, msgs, tools, job.opts, stop, onText, error);
    default:
        return Llm::openai(job.serverUrl, job.serverModel, msgs, tools, job.opts, stop, onText, error);
    }
}

QString Worker::callTool(const Job &job, const Llm::Call &c)
{
    if (c.name.isEmpty())
        return QStringLiteral("Error: that tool call can't be run: %1 (%2). Write it as {\"name\": \"<tool>\", \"arguments\": {…}}.")
            .arg(c.args.value("why").toString(QStringLiteral("it isn't valid JSON")), c.args.value("text").toString());
    if (const auto r = Tools::run(c.name, c.args, job.project))
        return r->ok ? r->text : QStringLiteral("Error: ") + r->text;
    for (const auto &s : m_servers)
        for (const Llm::ToolSpec &t : s->tools)
            if (Mcp::exposed(s->name, t.name) == c.name) {
                bool ok = true;
                const QString r = s->call(t.name, c.args, &ok);
                return ok ? r : QStringLiteral("Error: ") + r;
            }
    QStringList names;
    for (const Llm::ToolSpec &t : job.tools) names << t.name;
    return QStringLiteral("Error: there's no tool called %1. The tools are: %2.").arg(c.name, names.join(QStringLiteral(", ")));
}

QString Worker::meta(const Job &job, const QString &who, const Llm::Reply &r) const
{
    const QString engine = job.engine == 0 ? (job.modelName.isEmpty() ? tr("no model") : job.modelName) : job.serverModel;
    const QString speed = r.seconds > 0 && r.tokens > 0 ? QStringLiteral(" · %1 tok/s").arg(qRound(r.tokens / r.seconds)) : QString();
    return QStringLiteral("%1|%2 · %3 tokens%4").arg(who, engine).arg(r.tokens).arg(speed);
}

QList<Kept> Worker::turn(const Job &job, const QString &who, QList<Llm::Msg> msgs, const QList<Llm::ToolSpec> &tools, QString *error)
{
    QList<Kept> out;
    // Calls made this turn, with their results: a repeat gets the same result back.
    QList<QPair<QString, QString>> made;
    emit speaker(who);
    for (int round = 0; round <= 6; ++round) {
        // After six rounds of calls, it answers from what it has, with no more tools.
        const Llm::Reply r = generate(job, msgs, round == 6 ? QList<Llm::ToolSpec>() : tools, error);
        if (!error->isEmpty()) return out;
        QString said = r.text;
        if (said.trimmed().isEmpty() && stop)
            said = tr("(Stopped.)");
        else if (said.trimmed().isEmpty() && (r.calls.isEmpty() || round == 6))
            // Never an empty bubble: say so, so the person knows to ask again.
            said = tr("(No answer: the model stopped without writing one. Ask again, or try a larger model.)");
        Llm::Msg a(Llm::Role::Assistant, said);
        if (round < 6) a.calls = r.calls;
        out.append({a, meta(job, who, r)});
        // What a small model writes before its calls is often a guess at their results
        // ("1234 * 5678 is 7098312"): it goes on from the calls and their results alone.
        if (!a.calls.isEmpty()) a.content.clear();
        const QList<Llm::Call> calls = a.calls;
        msgs.append(a);
        if (calls.isEmpty() || stop) break;
        for (const Llm::Call &c : calls) {
            emit call(c.name, c.args);
            const QString key = c.name + compact(c.args);
            QString res;
            auto earlier = std::find_if(made.begin(), made.end(), [&](const auto &m) { return m.first == key; });
            if (earlier != made.end()) {
                res = earlier->second + QStringLiteral("\n(This call was made already, with the same arguments, and that was its result. Use it.)");
            } else {
                res = shorten(callTool(job, c));
                made.append({key, res});
            }
            emit result(c.name, res);
            Llm::Msg t(Llm::Role::Tool, res);
            t.name = c.name;
            out.append({t, QString()});
            msgs.append(t);
        }
        emit speaker(who);
    }
    return out;
}

QList<Kept> Worker::three(const Job &job, QString *error)
{
    QString request;
    for (qsizetype i = job.history.size() - 1; i >= 0; --i)
        if (job.history[i].role == Llm::Role::User) { request = job.history[i].content; break; }
    QList<Kept> kept;
    QStringList names;
    for (const Llm::ToolSpec &t : job.tools) names << t.name + QStringLiteral(": ") + t.description.left(80);
    const QList<Llm::Msg> planMsgs = {
        {Llm::Role::System,
         QStringLiteral("You are the planner. Write a short numbered plan, three to five steps, for answering the user's request well. "
                        "The assistant who follows it can use only these tools:\n%1\nSay which tool each step uses. Don't answer the "
                        "request itself, and don't work out or guess any results: the assistant gets them from the tools.")
             .arg(names.join(QLatin1Char('\n')))},
        {Llm::Role::User, request}};
    const QList<Kept> plan = turn(job, tr("Planner"), planMsgs, {}, error);
    kept += plan;
    if (!error->isEmpty() || stop) return kept;
    QList<Llm::Msg> doing = job.history;
    if (!doing.isEmpty() && doing.first().role == Llm::Role::System)
        doing.first().content += QStringLiteral("\n\nFollow this plan:\n") + (plan.isEmpty() ? QString() : plan.first().msg.content);
    const QList<Kept> done = turn(job, tr("Assistant"), doing, job.tools, error);
    kept += done;
    if (!error->isEmpty() || stop) return kept;
    QString answer;
    QStringList results;
    for (const Kept &k : done) {
        if (k.msg.role == Llm::Role::Assistant && !k.msg.content.isEmpty()) answer = k.msg.content;
        // The reviewer sees what the tools returned, to check the answer's facts against.
        if (k.msg.role == Llm::Role::Tool) results << k.msg.name + QStringLiteral(": ") + k.msg.content.left(600);
    }
    const QList<Llm::Msg> review = {
        {Llm::Role::System,
         QStringLiteral("You are the reviewer. Check the answer against the request, and against what the tools returned, for mistakes, "
                        "gaps and unclear parts. Where the answer and a tool's result differ, the tool is right. Then give the final "
                        "answer, improved, in full. Start with one line saying what you changed (or that it was right).")},
        {Llm::Role::User, QStringLiteral("The request:\n%1%2\n\nThe answer:\n%3")
                              .arg(request, results.isEmpty() ? QString() : QStringLiteral("\n\nWhat the tools returned:\n") + results.join('\n'), answer)}};
    kept += turn(job, tr("Reviewer"), review, {}, error);
    return kept;
}

void Worker::run(const Job &job)
{
    stop = false;
    QString error;
    const QList<Kept> kept = job.agents ? three(job, &error) : turn(job, tr("Assistant"), job.history, job.tools, &error);
    if (!error.isEmpty())
        emit failed(error);
    else
        emit finished(kept);
}

void Worker::announceServers(const QString &message)
{
    QList<ServerInfo> info;
    for (const auto &s : m_servers) info.append({s->name, s->address, s->tools});
    emit serversChanged(info, message);
}

void Worker::addServer(const QString &address)
{
    for (const auto &s : m_servers)
        if (s->address == address.trimmed()) return announceServers({});
    QString error;
    auto s = Mcp::Server::connect(address, &error);
    if (!s) return announceServers(error);
    const QString message = tr("Connected to %1: %n tool(s)", nullptr, int(s->tools.size())).arg(s->name);
    m_servers.push_back(std::move(s));
    announceServers(message);
}

void Worker::removeServer(const QString &address)
{
    std::erase_if(m_servers, [&](const auto &s) { return s->address == address; });
    announceServers({});
}
