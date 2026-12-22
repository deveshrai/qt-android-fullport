// The tools the model can call that come with the app: a calculator, the clock, a web
// page reader, and, in project assistant mode, the files in the chosen folder (and nothing
// outside it).
#pragma once

#include "llm.h"

#include <optional>

namespace Tools {

QList<Llm::ToolSpec> general();
QList<Llm::ToolSpec> project();

struct Outcome
{
    bool ok = true;
    QString text; // the result, or what went wrong
};
// Runs a built-in tool; nothing if `name` isn't one.
std::optional<Outcome> run(const QString &name, const QJsonObject &args, const QString &projectDir);

// The calculator on its own: the value, or why there's none.
std::optional<double> calc(const QString &expression, QString *error);
// HTML's readable text: no scripts, styles or tags, spaces collapsed.
QString textOf(const QString &html);
// A few lines about a project, for the system prompt.
QString overview(const QString &projectDir);
// How many entries a folder has at its top (-1 if it can't be read).
int entryCount(const QString &dir);

} // namespace Tools
