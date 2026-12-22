#include "llm.h"

#include "net.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QThread>

#include <llama.h>

#include <algorithm>
#include <mutex>

namespace Llm {

namespace {

QString compact(const QJsonObject &o) { return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact)); }

QJsonObject toolJson(const ToolSpec &t)
{
    return QJsonObject{{QStringLiteral("type"), QStringLiteral("function")},
                       {QStringLiteral("function"), QJsonObject{{QStringLiteral("name"), t.name},
                                                                {QStringLiteral("description"), t.description},
                                                                {QStringLiteral("parameters"), t.parameters}}}};
}

// The prompt's tool instructions, as Qwen2.5 was trained on them.
QString toolsPrompt(const QList<ToolSpec> &tools)
{
    QStringList list;
    for (const ToolSpec &t : tools)
        list << compact(toolJson(t));
    return QStringLiteral("\n\n# Tools\n\nYou may call one or more functions to assist with the user query.\n\n"
                          "You are provided with function signatures within <tools></tools> XML tags:\n<tools>\n%1\n</tools>\n\n"
                          "For each function call, return a json object with function name and arguments within <tool_call></tool_call> XML tags:\n"
                          "<tool_call>\n{\"name\": <function-name>, \"arguments\": <args-json-object>}\n</tool_call>")
        .arg(list.join(QLatin1Char('\n')));
}

// Keeps a server's address to its base: "http://host:11434/api/" → "http://host:11434".
QString base(QString url)
{
    url = url.trimmed();
    while (url.endsWith(QLatin1Char('/'))) url.chop(1);
    for (const char *suffix : {"/api", "/v1"})
        if (url.endsWith(QLatin1String(suffix))) url.chop(int(strlen(suffix)));
    return url;
}

} // namespace

QString chatml(const QList<Msg> &msgs, const QList<ToolSpec> &tools)
{
    QString out;
    for (qsizetype i = 0; i < msgs.size(); ++i) {
        const Msg &m = msgs[i];
        switch (m.role) {
        case Role::System:
            out += QStringLiteral("<|im_start|>system\n%1%2<|im_end|>\n").arg(m.content, tools.isEmpty() ? QString() : toolsPrompt(tools));
            break;
        case Role::User:
            out += QStringLiteral("<|im_start|>user\n%1<|im_end|>\n").arg(m.content);
            break;
        case Role::Assistant: {
            QString body = m.content;
            for (const Call &c : m.calls)
                body += QStringLiteral("\n<tool_call>\n%1\n</tool_call>")
                            .arg(compact(QJsonObject{{QStringLiteral("name"), c.name}, {QStringLiteral("arguments"), c.args}}));
            out += QStringLiteral("<|im_start|>assistant\n%1<|im_end|>\n").arg(body.trimmed());
            break;
        }
        case Role::Tool: {
            // Consecutive results share one user turn.
            const bool first = i == 0 || msgs[i - 1].role != Role::Tool;
            const bool last = i + 1 == msgs.size() || msgs[i + 1].role != Role::Tool;
            if (first) out += QStringLiteral("<|im_start|>user");
            out += QStringLiteral("\n<tool_response>\n%1\n</tool_response>").arg(m.content);
            if (last) out += QStringLiteral("<|im_end|>\n");
            break;
        }
        }
    }
    return out + QStringLiteral("<|im_start|>assistant\n");
}

QPair<QString, QList<Call>> splitCalls(const QString &text)
{
    static const QString open = QStringLiteral("<tool_call>"), close = QStringLiteral("</tool_call>");
    QString said;
    QList<Call> calls;
    qsizetype at = 0;
    for (;;) {
        const qsizetype start = text.indexOf(open, at);
        if (start < 0) break;
        said += text.mid(at, start - at);
        const qsizetype bodyAt = start + open.size();
        const qsizetype end = text.indexOf(close, bodyAt);
        const QString body = (end < 0 ? text.mid(bodyAt) : text.mid(bodyAt, end - bodyAt)).trimmed();
        at = end < 0 ? text.size() : end + close.size();
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(body.toUtf8(), &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            const QJsonObject v = doc.object();
            const QString name = v.value(QLatin1String("name")).toString();
            if (!name.isEmpty()) {
                const QJsonValue a = v.value(QLatin1String("arguments"));
                QJsonObject args = a.isString() ? QJsonDocument::fromJson(a.toString().toUtf8()).object() : a.toObject();
                calls.append({name, args});
            } else {
                calls.append({QString(), {{QStringLiteral("text"), body}, {QStringLiteral("why"), QStringLiteral("it has no \"name\"")}}});
            }
        } else if (!body.isEmpty()) {
            // A call the model got wrong is still a call: it's told so, and tries again.
            calls.append({QString(), {{QStringLiteral("text"), body}}});
        }
    }
    said += text.mid(at);
    return {said.trimmed(), calls};
}

// --- The built-in engine ---

namespace {
void initBackend()
{
    static std::once_flag once;
    std::call_once(once, [] {
        llama_log_set([](ggml_log_level level, const char *text, void *) {
            if (level >= GGML_LOG_LEVEL_ERROR) fputs(text, stderr);
        }, nullptr);
        llama_backend_init();
    });
}

int threads()
{
    const int n = QThread::idealThreadCount();
#ifdef Q_OS_ANDROID
    // Phones pair a few fast cores with slow ones; work split over all of them waits on
    // the slow ones.
    return std::clamp(n / 2, 2, 4);
#else
    return std::clamp(n - 2, 2, 8);
#endif
}

// How much of the context a prompt may fill, leaving room for the answer.
constexpr int kContext = 8192, kPromptLimit = 6000;
} // namespace

Local::~Local()
{
    if (m_ctx) llama_free(m_ctx);
    if (m_model) llama_model_free(m_model);
}

QString Local::load(const QString &gguf, const QString &name)
{
    initBackend();
    llama_model_params mp = llama_model_default_params();
    mp.n_gpu_layers = 0;
    m_model = llama_model_load_from_file(gguf.toUtf8().constData(), mp);
    if (!m_model)
        return QStringLiteral("Couldn't load %1: is it a whole GGUF model?").arg(gguf);
    llama_context_params cp = llama_context_default_params();
    cp.n_ctx = kContext;
    cp.n_batch = 512;
    cp.n_ubatch = 512;
    cp.n_threads = threads();
    cp.n_threads_batch = threads();
    m_ctx = llama_init_from_model(m_model, cp);
    if (!m_ctx)
        return QStringLiteral("Couldn't make room for the model (out of memory?)");
    m_name = name;
    return {};
}

std::vector<int> Local::tokenize(const QString &text) const
{
    const QByteArray utf8 = text.toUtf8();
    const llama_vocab *vocab = llama_model_get_vocab(m_model);
    std::vector<llama_token> ids(utf8.size() + 16);
    int n = llama_tokenize(vocab, utf8.constData(), int(utf8.size()), ids.data(), int(ids.size()), false, true);
    if (n < 0) {
        ids.resize(-n);
        n = llama_tokenize(vocab, utf8.constData(), int(utf8.size()), ids.data(), int(ids.size()), false, true);
    }
    ids.resize(std::max(n, 0));
    return ids;
}

Reply Local::generate(const QList<Msg> &input, const QList<ToolSpec> &tools, Opts o, const std::atomic<bool> &stop,
                      const OnText &onText, QString *error)
{
    Reply reply;
    const llama_vocab *vocab = llama_model_get_vocab(m_model);
    // Keep within the prompt limit: first shorten the longest tool results, then drop the
    // oldest turns after the system prompt, but never the question being answered.
    QList<Msg> msgs = input;
    std::vector<int> ids = tokenize(chatml(msgs, tools));
    while (int(ids.size()) > kPromptLimit) {
        Msg *longest = nullptr;
        for (Msg &m : msgs)
            if (m.role == Role::Tool && m.content.size() > 800 && (!longest || m.content.size() > longest->content.size()))
                longest = &m;
        qsizetype lastUser = -1;
        for (qsizetype i = msgs.size() - 1; i >= 0; --i)
            if (msgs[i].role == Role::User) { lastUser = i; break; }
        if (longest)
            longest->content = longest->content.left(longest->content.size() / 2) + QStringLiteral("\n… (shortened)");
        else if (lastUser > 1)
            msgs.removeAt(1);
        else
            break;
        ids = tokenize(chatml(msgs, tools));
    }
    if (int(ids.size()) + 8 > kContext) {
        *error = QStringLiteral("The conversation is too long for the model. Start a new chat.");
        return reply;
    }

    // What the context already holds of this prompt is kept; the rest is read.
    llama_memory_t mem = llama_get_memory(m_ctx);
    size_t same = 0;
    while (same < m_cached.size() && same < ids.size() && m_cached[same] == ids[same]) ++same;
    if (same == ids.size()) --same; // the last token is read again, for its logits
    llama_memory_seq_rm(mem, 0, llama_pos(same), -1);
    m_cached.resize(same);

    llama_batch_ext *batch = llama_batch_ext_init(m_ctx);
    auto decode = [&](const int *tokens, int n, int pos0) {
        llama_batch_ext_clear(batch);
        for (int i = 0; i < n; ++i) {
            const int32_t idx = llama_batch_ext_add_token(batch, 0, tokens[i]);
            const llama_pos pos = pos0 + i;
            llama_batch_ext_set_pos(batch, idx, &pos);
        }
        llama_batch_ext_set_output_logits(batch, n - 1, true);
        return llama_process(m_ctx, LLAMA_PROCESS_TYPE_DECODE, batch) == 0;
    };
    // The prompt is read 256 tokens at a time, so Stop works while a long one is read.
    for (size_t at = same; at < ids.size(); at += 256) {
        if (stop) {
            llama_batch_ext_free(batch);
            return reply;
        }
        const int n = int(std::min<size_t>(256, ids.size() - at));
        if (!decode(ids.data() + at, n, int(at))) {
            llama_batch_ext_free(batch);
            m_cached.clear();
            llama_memory_clear(mem, true);
            *error = QStringLiteral("The model couldn't read the prompt.");
            return reply;
        }
        m_cached.insert(m_cached.end(), ids.begin() + at, ids.begin() + at + n);
    }

    // Qwen2.5's own settings: the 20 likeliest tokens, then the top 80% of those, with a
    // light penalty on repeating the last 64.
    llama_sampler *smpl = llama_sampler_chain_init(llama_sampler_chain_default_params());
    llama_sampler_chain_add(smpl, llama_sampler_init_penalties(llama_vocab_n_tokens(vocab), 64, 1.05f, 0.0f, 0.0f));
    if (o.temperature <= 0.01) {
        llama_sampler_chain_add(smpl, llama_sampler_init_greedy());
    } else {
        llama_sampler_chain_add(smpl, llama_sampler_init_top_k(20));
        llama_sampler_chain_add(smpl, llama_sampler_init_top_p(0.8f, 1));
        llama_sampler_chain_add(smpl, llama_sampler_init_temp(float(o.temperature)));
        // A new seed each time, so asking again can give a different answer.
        llama_sampler_chain_add(smpl, llama_sampler_init_dist(QRandomGenerator::global()->generate()));
    }

    // Speed is generation's: from after the prompt is read.
    QElapsedTimer clock;
    clock.start();
    QByteArray bytes;
    qsizetype shownLength = 0;
    for (int i = 0; i < o.maxTokens && !stop; ++i) {
        const llama_token next = llama_sampler_sample(smpl, m_ctx, -1);
        if (llama_vocab_is_eog(vocab, next))
            break;
        char buf[256];
        const int n = llama_token_to_piece(vocab, next, buf, sizeof buf, 0, true);
        if (n > 0) bytes.append(buf, n);
        ++reply.tokens;
        // What it says, up to a tool call, once it's whole characters.
        QString visible = QString::fromUtf8(bytes);
        visible = visible.left(visible.indexOf(QLatin1String("<tool_call>")) < 0 ? visible.size() : visible.indexOf(QLatin1String("<tool_call>")));
        while (visible.endsWith(QLatin1Char('<'))) visible.chop(1);
        if (visible.size() > shownLength && !visible.endsWith(QChar(0xfffd))) {
            onText(visible);
            shownLength = visible.size();
        }
        const int pos = int(m_cached.size());
        if (pos + 1 >= kContext || !decode(&next, 1, pos))
            break;
        m_cached.push_back(next);
    }
    reply.seconds = clock.nsecsElapsed() / 1e9;
    llama_sampler_free(smpl);
    llama_batch_ext_free(batch);
    const auto [said, calls] = splitCalls(QString::fromUtf8(bytes));
    reply.text = said;
    reply.calls = calls;
    return reply;
}

// --- Servers ---

namespace {
QJsonArray toolArray(const QList<ToolSpec> &tools)
{
    QJsonArray a;
    for (const ToolSpec &t : tools) a.append(toolJson(t));
    return a;
}
const Net::Headers kJson = {{"Content-Type", "application/json"}};
} // namespace

Reply ollama(const QString &url, const QString &model, const QList<Msg> &msgs, const QList<ToolSpec> &tools, Opts o,
             const std::atomic<bool> &stop, const OnText &onText, QString *error)
{
    QJsonArray messages;
    for (const Msg &m : msgs) {
        switch (m.role) {
        case Role::System: messages.append(QJsonObject{{"role", "system"}, {"content", m.content}}); break;
        case Role::User: messages.append(QJsonObject{{"role", "user"}, {"content", m.content}}); break;
        case Role::Assistant: {
            QJsonArray calls;
            for (const Call &c : m.calls)
                calls.append(QJsonObject{{"function", QJsonObject{{"name", c.name}, {"arguments", c.args}}}});
            messages.append(QJsonObject{{"role", "assistant"}, {"content", m.content}, {"tool_calls", calls}});
            break;
        }
        case Role::Tool: messages.append(QJsonObject{{"role", "tool"}, {"content", m.content}, {"tool_name", m.name}}); break;
        }
    }
    QJsonObject body{{"model", model}, {"messages", messages}, {"stream", true},
                     {"options", QJsonObject{{"temperature", o.temperature}, {"num_predict", o.maxTokens}}}};
    if (!tools.isEmpty()) body.insert("tools", toolArray(tools));
    Reply reply;
    QElapsedTimer clock;
    clock.start();
    QString streamError;
    bool done = false;
    const Net::Result r = Net::request("POST", QUrl(base(url) + "/api/chat"), QJsonDocument(body).toJson(QJsonDocument::Compact),
                                       kJson, 600000, &stop, [&](const QByteArray &line) {
        if (done) return;
        const QJsonObject v = QJsonDocument::fromJson(line).object();
        if (v.isEmpty()) return;
        if (v.contains("error")) { streamError = v.value("error").toString(); return; }
        const QJsonObject msg = v.value("message").toObject();
        const QString t = msg.value("content").toString();
        if (!t.isEmpty()) {
            reply.text += t;
            ++reply.tokens;
            onText(reply.text);
        }
        for (const QJsonValue c : msg.value("tool_calls").toArray()) {
            const QJsonObject f = c.toObject().value("function").toObject();
            reply.calls.append({f.value("name").toString(), f.value("arguments").toObject()});
        }
        if (v.value("done").toBool()) {
            if (v.contains("eval_count")) reply.tokens = v.value("eval_count").toInt();
            done = true;
        }
    });
    if (!streamError.isEmpty())
        *error = QStringLiteral("Ollama: %1").arg(streamError);
    else if (!r.ok() && !stop)
        *error = QStringLiteral("Ollama at %1: %2").arg(base(url), r.reason());
    reply.seconds = clock.nsecsElapsed() / 1e9;
    return reply;
}

Reply openai(const QString &url, const QString &model, const QList<Msg> &msgs, const QList<ToolSpec> &tools, Opts o,
             const std::atomic<bool> &stop, const OnText &onText, QString *error)
{
    int n = 0;
    QStringList ids;
    QJsonArray messages;
    for (const Msg &m : msgs) {
        switch (m.role) {
        case Role::System: messages.append(QJsonObject{{"role", "system"}, {"content", m.content}}); break;
        case Role::User: messages.append(QJsonObject{{"role", "user"}, {"content", m.content}}); break;
        case Role::Assistant:
            if (m.calls.isEmpty()) {
                messages.append(QJsonObject{{"role", "assistant"}, {"content", m.content}});
            } else {
                ids.clear();
                QJsonArray calls;
                for (const Call &c : m.calls) {
                    const QString id = QStringLiteral("call_%1").arg(++n);
                    ids << id;
                    calls.append(QJsonObject{{"id", id}, {"type", "function"},
                                             {"function", QJsonObject{{"name", c.name}, {"arguments", compact(c.args)}}}});
                }
                messages.append(QJsonObject{{"role", "assistant"}, {"content", m.content}, {"tool_calls", calls}});
            }
            break;
        case Role::Tool:
            messages.append(QJsonObject{{"role", "tool"}, {"tool_call_id", ids.isEmpty() ? QStringLiteral("call_0") : ids.takeFirst()},
                                        {"content", m.content}});
            break;
        }
    }
    QJsonObject body{{"model", model}, {"messages", messages}, {"stream", true}, {"temperature", o.temperature}, {"max_tokens", o.maxTokens}};
    if (!tools.isEmpty()) body.insert("tools", toolArray(tools));
    Reply reply;
    QElapsedTimer clock;
    clock.start();
    // Tool calls arrive in pieces, by index.
    QList<QPair<QString, QString>> parts;
    bool done = false;
    const Net::Result r = Net::request("POST", QUrl(base(url) + "/v1/chat/completions"),
                                       QJsonDocument(body).toJson(QJsonDocument::Compact), kJson, 600000, &stop,
                                       [&](const QByteArray &line) {
        if (done || !line.startsWith("data:")) return;
        const QByteArray data = line.mid(5).trimmed();
        if (data == "[DONE]") { done = true; return; }
        const QJsonObject delta = QJsonDocument::fromJson(data).object().value("choices").toArray().at(0).toObject().value("delta").toObject();
        const QString t = delta.value("content").toString();
        if (!t.isEmpty()) {
            reply.text += t;
            ++reply.tokens;
            onText(reply.text);
        }
        for (const QJsonValue cv : delta.value("tool_calls").toArray()) {
            const QJsonObject c = cv.toObject();
            const int i = c.value("index").toInt();
            while (parts.size() <= i) parts.append(QPair<QString, QString>());
            const QJsonObject f = c.value("function").toObject();
            parts[i].first += f.value("name").toString();
            parts[i].second += f.value("arguments").toString();
        }
    });
    if (!r.ok() && !stop)
        *error = QStringLiteral("The server at %1: %2").arg(base(url), r.reason());
    for (const auto &[name, args] : parts)
        if (!name.isEmpty()) reply.calls.append({name, QJsonDocument::fromJson(args.toUtf8()).object()});
    // Some servers write the call into the text the Qwen way.
    if (reply.calls.isEmpty() && reply.text.contains(QLatin1String("<tool_call>"))) {
        const auto [said, calls] = splitCalls(reply.text);
        reply.text = said;
        reply.calls = calls;
    }
    reply.seconds = clock.nsecsElapsed() / 1e9;
    return reply;
}

QPair<bool, QString> testServer(const QString &url, const QString &model, bool isOllama)
{
    const Net::Result r = Net::request("GET", QUrl(base(url) + (isOllama ? "/api/tags" : "/v1/models")), {}, {}, 5000);
    if (!r.ok())
        return {false, QStringLiteral("No answer from %1: %2").arg(base(url), r.reason())};
    const QJsonObject v = QJsonDocument::fromJson(r.body).object();
    QStringList names;
    for (const QJsonValue m : v.value(isOllama ? "models" : "data").toArray())
        names << m.toObject().value(isOllama ? "name" : "id").toString();
    for (const QString &n : names)
        if (n == model || n.section(QLatin1Char(':'), 0, 0) == model)
            return {true, QStringLiteral("Connected: %1 is ready.").arg(model)};
    if (names.isEmpty())
        return {false, QStringLiteral("Connected, but it has no models.")};
    return {false, QStringLiteral("Connected, but there's no %1. It has: %2.").arg(model, names.join(QStringLiteral(", ")))};
}

} // namespace Llm
