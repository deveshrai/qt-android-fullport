#include "jsrunner.h"

#include <QJSEngine>
#include <QRegularExpression>
#include <QTimer>

static const char kPrelude[] = R"(
(function (host) {
  function show(v) {
    if (typeof v === "string") return v;
    if (v instanceof Error) return v.name + ": " + v.message;
    if (typeof v === "function") return "[Function " + (v.name || "anonymous") + "]";
    if (v === undefined) return "undefined";
    try { const s = JSON.stringify(v); return s === undefined ? String(v) : s; }
    catch (e) { return String(v); }
  }
  function writer(kind) {
    return function () { host.write(kind, Array.prototype.map.call(arguments, show).join(" ")); };
  }
  return {
    console: { log: writer(0), info: writer(1), warn: writer(2), error: writer(3), debug: writer(0) },
    setTimeout: function (fn, ms) { host.setTimeout(fn, ms || 0); },
    __show: show
  };
})
)";

JsRunner::JsRunner() = default;

JsRunner::~JsRunner()
{
    delete m_engine;
}

void JsRunner::interrupt()
{
    if (QJSEngine *e = m_live.loadAcquire())
        e->setInterrupted(true);
}

void JsRunner::reset()
{
    m_live.storeRelease(nullptr);
    delete m_engine;
    m_engine = new QJSEngine;
    m_live.storeRelease(m_engine);
    ++m_generation;
    // QJSEngine has no globalThis: the prelude returns the globals and they are set here.
    QJSValue global = m_engine->globalObject();
    global.setProperty(QStringLiteral("globalThis"), global);
    const QJSValue globals = m_engine->evaluate(QString::fromUtf8(kPrelude))
                                 .call({m_engine->newQObject(new JsHost(this))});
    for (const char *name : {"console", "setTimeout", "__show"})
        global.setProperty(QString::fromLatin1(name), globals.property(QString::fromLatin1(name)));
}

void JsRunner::report(const QJSValue &error)
{
    QString text = error.toString();
    const int line = error.property(QStringLiteral("lineNumber")).toInt();
    if (line > 0)
        text += QStringLiteral(" (line %1)").arg(line);
    emit output(Error, text);
}

bool JsRunner::exec(const QString &code, const QString &fileName, bool showResult)
{
    m_engine->setInterrupted(false);
    const QJSValue result = m_engine->evaluate(code, fileName);
    if (m_engine->isInterrupted()) {
        m_engine->setInterrupted(false);
        emit output(Error, tr("Stopped: the script ran too long (a loop that never ends?)"));
        return false;
    }
    if (result.isError()) {
        report(result);
        return false;
    }
    if (showResult && !result.isUndefined())
        emit output(Result, m_engine->globalObject().property(QStringLiteral("__show"))
                                .call({result}).toString());
    return true;
}

void JsRunner::run(const QString &code)
{
    reset();
    emit started();
    emit finished(exec(shareTopLevelScope(code), QStringLiteral("script.js"), false));
}

void JsRunner::evaluate(const QString &line)
{
    if (!m_engine)
        reset();
    emit output(Echo, line);
    emit started();
    emit finished(exec(shareTopLevelScope(line), QStringLiteral("console"), true));
}

void JsHost::write(int kind, const QString &text)
{
    emit m_runner->output(kind, text);
}

void JsHost::setTimeout(const QJSValue &callback, int ms)
{
    if (!callback.isCallable())
        return;
    const int generation = m_runner->m_generation;
    QJSValue fn = callback;
    QTimer::singleShot(qMax(0, ms), m_runner, [this, fn, generation]() mutable {
        if (generation != m_runner->m_generation)
            return;
        m_runner->m_engine->setInterrupted(false);
        const QJSValue r = fn.call();
        if (r.isError())
            m_runner->report(r);
    });
}

QString shareTopLevelScope(const QString &code)
{
    // Only declarations that start a line at column 0 are the file's top level.
    static const QRegularExpression letConst(QStringLiteral("^(let|const)(\\s)"),
                                             QRegularExpression::MultilineOption);
    static const QRegularExpression cls(QStringLiteral("^class\\s+([A-Za-z_$][\\w$]*)"),
                                        QRegularExpression::MultilineOption);
    QString out = code;
    out.replace(letConst, QStringLiteral("var\\2"));
    out.replace(cls, QStringLiteral("var \\1 = class \\1"));
    return out;
}
