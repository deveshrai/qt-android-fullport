// Runs JavaScript with Qt's QJSEngine on a worker thread, so a long script doesn't freeze
// the window and a runaway one can be stopped. console.log/info/warn/error and setTimeout
// are provided; output comes back through the output() signal.
#pragma once

#include <QAtomicPointer>
#include <QJSValue>
#include <QObject>

class QJSEngine;

class JsRunner : public QObject
{
    Q_OBJECT
public:
    enum Kind { Log, Info, Warn, Error, Result, Echo };
    Q_ENUM(Kind)

    JsRunner();
    ~JsRunner() override;

    // Thread-safe: stops the script that is running now.
    void interrupt();

public slots:
    void run(const QString &code);      // a fresh scope, then the file
    void evaluate(const QString &line); // in the file's scope (the console's input line)

signals:
    void output(int kind, const QString &text);
    void started();
    void finished(bool ok);

private:
    friend class JsHost;
    void reset();
    bool exec(const QString &code, const QString &fileName, bool showResult);
    void report(const QJSValue &error);

    QJSEngine *m_engine = nullptr;
    QAtomicPointer<QJSEngine> m_live;
    int m_generation = 0; // timers from an earlier run don't fire into a new one
};

// The object scripts see as __host (console and timers call into it).
class JsHost : public QObject
{
    Q_OBJECT
public:
    explicit JsHost(JsRunner *runner) : m_runner(runner) {}
    Q_INVOKABLE void write(int kind, const QString &text);
    Q_INVOKABLE void setTimeout(const QJSValue &callback, int ms);

private:
    JsRunner *m_runner;
};

// Top-level let, const and class become var, so later evaluations (the console) see them:
// QJSEngine gives each evaluate() call its own lexical scope.
QString shareTopLevelScope(const QString &code);
