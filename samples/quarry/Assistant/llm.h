// What every engine shares (chat messages, tool calls, tool descriptions) and the three
// engines: the built-in one (a GGUF model run in this process by llama.cpp), Ollama, and
// any OpenAI-compatible server (llama.cpp's llama-server, LM Studio…).
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>

#include <atomic>
#include <functional>
#include <vector>

struct llama_model;
struct llama_context;

namespace Llm {

enum class Role { System, User, Assistant, Tool };

struct Call
{
    QString name;     // empty: a call the model wrote wrong
    QJsonObject args;
};

struct Msg
{
    Role role = Role::User;
    QString content;
    QList<Call> calls; // an assistant's tool calls
    QString name;      // a tool result's tool
    Msg() = default;
    Msg(Role r, const QString &c) : role(r), content(c) {}
};

struct ToolSpec
{
    QString name, description;
    QJsonObject parameters; // a JSON Schema object
};

// What a generation produced.
struct Reply
{
    QString text;
    QList<Call> calls;
    int tokens = 0;
    double seconds = 0;
};

struct Opts
{
    double temperature = 0.7;
    int maxTokens = 1024;
};

using OnText = std::function<void(const QString &soFar)>;

// ChatML, Qwen's chat format, with tool calls and results the way Qwen2.5 writes them.
QString chatml(const QList<Msg> &msgs, const QList<ToolSpec> &tools);
// Splits a model's output into what it says and the tool calls it makes.
QPair<QString, QList<Call>> splitCalls(const QString &text);

// A GGUF model loaded in memory, with its context. The tokens already read stay in the
// context, so the next prompt only reads what's new after them.
class Local
{
public:
    ~Local();
    // Returns an error, or empty when loaded.
    QString load(const QString &gguf, const QString &name);
    QString name() const { return m_name; }
    Reply generate(const QList<Msg> &msgs, const QList<ToolSpec> &tools, Opts o, const std::atomic<bool> &stop,
                   const OnText &onText, QString *error);

private:
    std::vector<int> tokenize(const QString &text) const;
    llama_model *m_model = nullptr;
    llama_context *m_ctx = nullptr;
    QString m_name;
    std::vector<int> m_cached; // what the context holds, from position 0
};

Reply ollama(const QString &url, const QString &model, const QList<Msg> &msgs, const QList<ToolSpec> &tools, Opts o,
             const std::atomic<bool> &stop, const OnText &onText, QString *error);
Reply openai(const QString &url, const QString &model, const QList<Msg> &msgs, const QList<ToolSpec> &tools, Opts o,
             const std::atomic<bool> &stop, const OnText &onText, QString *error);
// Whether a server answers, and has the model: the message to show, and whether it's good.
QPair<bool, QString> testServer(const QString &url, const QString &model, bool isOllama);

} // namespace Llm
