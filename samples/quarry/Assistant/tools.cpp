#include "tools.h"

#include "net.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QTimeZone>

#include <cmath>

namespace Tools {

namespace {

Llm::ToolSpec spec(const QString &name, const QString &description, const char *parameters)
{
    return {name, description, QJsonDocument::fromJson(parameters).object()};
}

// --- The calculator: a small recursive-descent parser ---
struct Parser
{
    QString s;
    qsizetype i = 0;
    QString error;

    void ws() { while (i < s.size() && s[i].isSpace()) ++i; }
    bool eat(QChar c)
    {
        ws();
        if (i < s.size() && s[i] == c) { ++i; return true; }
        return false;
    }
    double expr()
    {
        double v = term();
        for (;;) {
            if (!error.isEmpty()) return 0;
            if (eat('+')) v += term();
            else if (eat('-')) v -= term();
            else return v;
        }
    }
    double term()
    {
        double v = power();
        for (;;) {
            if (!error.isEmpty()) return 0;
            if (eat('*')) v *= power();
            else if (eat('/')) {
                const double d = power();
                if (d == 0) { error = QStringLiteral("Division by zero."); return 0; }
                v /= d;
            } else if (eat('%')) v = std::fmod(v, power());
            else return v;
        }
    }
    // -2^2 is -4: the sign applies to the power.
    double power()
    {
        if (eat('-')) return -power();
        if (eat('+')) return power();
        const double b = atom();
        if (eat('^')) return std::pow(b, power());
        return b;
    }
    double atom()
    {
        ws();
        if (eat('(')) {
            const double v = expr();
            if (!eat(')') && error.isEmpty()) error = QStringLiteral("A ( isn't closed.");
            return v;
        }
        const qsizetype start = i;
        while (i < s.size() && (s[i].isDigit() || s[i] == '.' || s[i] == '_' || s[i] == ',')) ++i;
        if (i > start) {
            QString t = s.mid(start, i - start);
            t.remove('_').remove(',');
            bool ok = false;
            const double v = t.toDouble(&ok);
            if (!ok) error = QStringLiteral("%1 isn't a number.").arg(t);
            return v;
        }
        while (i < s.size() && s[i].isLetter()) ++i;
        const QString word = s.mid(start, i - start).toLower();
        if (word == QLatin1String("pi")) return M_PI;
        if (word == QLatin1String("e")) return M_E;
        if (word.isEmpty()) { error = QStringLiteral("Expected a number."); return 0; }
        const double x = atom();
        if (word == QLatin1String("sqrt")) return std::sqrt(x);
        if (word == QLatin1String("sin")) return std::sin(x);
        if (word == QLatin1String("cos")) return std::cos(x);
        if (word == QLatin1String("tan")) return std::tan(x);
        if (word == QLatin1String("ln")) return std::log(x);
        if (word == QLatin1String("log")) return std::log10(x);
        if (word == QLatin1String("abs")) return std::abs(x);
        if (word == QLatin1String("exp")) return std::exp(x);
        error = QStringLiteral("Unknown function %1.").arg(word);
        return 0;
    }
};

// --- Project files ---
const QStringList kSkip = {".git", "target", "node_modules", ".venv", "build", "dist", ".idea"};

bool isContent(const QString &root) { return root.startsWith(QLatin1String("content:")); }

// `rel` inside `root`, or an error if it would leave it.
QString inside(const QString &root, QString rel, QString *error)
{
    rel = rel.trimmed();
    while (rel.startsWith('/')) rel.remove(0, 1);
    if (rel.isEmpty() || rel == QLatin1String(".")) return root;
    // A content:// folder (Android's picker) can't be made canonical: refuse ".." instead.
    if (isContent(root)) {
        if (rel.split('/').contains(QStringLiteral(".."))) { *error = QStringLiteral("That's outside the project."); return {}; }
        QString p = root;
        for (const QString &part : rel.split('/', Qt::SkipEmptyParts)) p += QLatin1Char('/') + part;
        return p;
    }
    const QString base = QFileInfo(root).canonicalFilePath();
    const QString p = QFileInfo(QDir(base).filePath(rel)).canonicalFilePath();
    if (p.isEmpty()) { *error = QStringLiteral("There's no %1 in the project.").arg(rel); return {}; }
    if (p != base && !p.startsWith(base + QLatin1Char('/'))) { *error = QStringLiteral("That's outside the project."); return {}; }
    return p;
}

QString relative(const QString &root, const QString &path)
{
    QString r = path.mid(root.size());
    while (r.startsWith('/')) r.remove(0, 1);
    return r;
}

Outcome list(const QString &root, const QString &rel)
{
    QString error;
    const QString dir = inside(root, rel, &error);
    if (dir.isEmpty()) return {false, error};
    QStringList rows;
    const QFileInfoList entries = QDir(dir).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QFileInfo &e : entries) {
        if (kSkip.contains(e.fileName())) continue;
        rows << (e.isDir() ? e.fileName() + QLatin1Char('/') : QStringLiteral("%1 (%2 bytes)").arg(e.fileName()).arg(e.size()));
    }
    rows.sort();
    if (rows.size() > 200) rows.resize(200);
    if (entries.isEmpty() && !QFileInfo(dir).isDir()) return {false, QStringLiteral("%1 isn't a folder.").arg(rel)};
    return {true, rows.join(QLatin1Char('\n'))};
}

Outcome read(const QString &root, const QString &rel, int start)
{
    if (rel.trimmed().isEmpty() || rel.trimmed() == QLatin1String("."))
        return {false, QStringLiteral("Give a file's path, like src/main.cpp (list_files shows them).")};
    QString error;
    const QString path = inside(root, rel, &error);
    if (path.isEmpty()) return {false, error};
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 4'000'000) return {false, QStringLiteral("%1 isn't a text file.").arg(rel)};
    const QByteArray data = f.readAll();
    if (data.contains('\0')) return {false, QStringLiteral("%1 isn't a text file.").arg(rel)};
    const QStringList lines = QString::fromUtf8(data).split(QLatin1Char('\n'));
    const int from = std::max(start, 1) - 1;
    const int to = int(std::min<qsizetype>(from + 400, lines.size()));
    QString out;
    for (int k = std::min<int>(from, int(lines.size())); k < to; ++k)
        out += QStringLiteral("%1 %2\n").arg(k + 1, 4).arg(lines[k]);
    if (to < lines.size())
        out += QStringLiteral("… %1 more lines (start_line %2 reads on)").arg(lines.size() - to).arg(to + 1);
    return {true, out};
}

Outcome search(const QString &root, const QString &text)
{
    if (text.trimmed().isEmpty()) return {false, QStringLiteral("Say what to search for.")};
    const QString base = isContent(root) ? root : QFileInfo(root).canonicalFilePath();
    QStringList hits;
    QStringList stack{base};
    while (!stack.isEmpty()) {
        const QString dir = stack.takeLast();
        for (const QFileInfo &e : QDir(dir).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot)) {
            const QString n = e.fileName();
            if (kSkip.contains(n) || n.startsWith('.')) continue;
            if (e.isDir()) { stack << e.filePath(); continue; }
            if (e.size() >= 1'000'000) continue;
            QFile f(e.filePath());
            if (!f.open(QIODevice::ReadOnly)) continue;
            const QByteArray data = f.readAll();
            if (data.contains('\0')) continue;
            const QStringList lines = QString::fromUtf8(data).split(QLatin1Char('\n'));
            for (qsizetype k = 0; k < lines.size(); ++k) {
                if (!lines[k].contains(text, Qt::CaseInsensitive)) continue;
                hits << QStringLiteral("%1:%2: %3").arg(relative(base, e.filePath())).arg(k + 1).arg(lines[k].trimmed());
                if (hits.size() >= 40) return {true, hits.join(QLatin1Char('\n'))};
            }
        }
    }
    return {true, hits.isEmpty() ? QStringLiteral("No line contains \"%1\".").arg(text) : hits.join(QLatin1Char('\n'))};
}

Outcome readPage(const QString &url)
{
    if (!url.startsWith(QLatin1String("http://")) && !url.startsWith(QLatin1String("https://")))
        return {false, QStringLiteral("Give a full address, starting with https://")};
    const Net::Result r = Net::request("GET", QUrl(url), {}, {}, 20000, nullptr, {}, 4 << 20);
    if (!r.ok()) return {false, QStringLiteral("Couldn't fetch it: %1").arg(r.reason())};
    return {true, textOf(QString::fromUtf8(r.body)).left(4000)};
}

} // namespace

QList<Llm::ToolSpec> general()
{
    return {
        spec("calculator", "Works out an arithmetic expression exactly: + - * / ^, parentheses, sqrt, sin, cos, tan, ln, log, abs, pi, e.",
             R"({"type":"object","properties":{"expression":{"type":"string"}},"required":["expression"]})"),
        spec("current_time", "Today's date, the day of the week and the time here.", R"({"type":"object","properties":{}})"),
        spec("read_web_page", "Fetches a web page and returns its text (the first 4,000 characters).",
             R"({"type":"object","properties":{"url":{"type":"string"}},"required":["url"]})"),
    };
}

QList<Llm::ToolSpec> project()
{
    return {
        spec("list_files", "Lists the files and folders in a folder of the project (default: its top).",
             R"({"type":"object","properties":{"path":{"type":"string","description":"Relative to the project"}}})"),
        spec("read_file", "Reads a text file of the project, up to 400 lines from start_line.",
             R"({"type":"object","properties":{"path":{"type":"string"},"start_line":{"type":"integer"}},"required":["path"]})"),
        spec("search_files", "Finds lines containing some text in the project's text files (up to 40).",
             R"({"type":"object","properties":{"text":{"type":"string"}},"required":["text"]})"),
    };
}

std::optional<double> calc(const QString &expression, QString *error)
{
    Parser p;
    p.s = QString(expression).replace(QChar(0xd7), '*').replace(QChar(0xf7), '/').replace(QLatin1String("**"), QLatin1String("^"));
    const double v = p.expr();
    p.ws();
    if (p.error.isEmpty() && p.i != p.s.size())
        p.error = QStringLiteral("Couldn't read \"%1\" past \"%2\".").arg(expression, p.s.mid(p.i));
    if (p.error.isEmpty() && !std::isfinite(v))
        p.error = QStringLiteral("The result isn't a finite number.");
    if (!p.error.isEmpty()) { *error = p.error; return std::nullopt; }
    return v;
}

std::optional<Outcome> run(const QString &name, const QJsonObject &args, const QString &projectDir)
{
    const auto s = [&](const char *k) { return args.value(QLatin1String(k)).toString(); };
    if (name == QLatin1String("calculator")) {
        if (s("expression").trimmed().isEmpty())
            return Outcome{false, QStringLiteral("Give the whole sum as one expression, like {\"expression\": \"38 + 905\"}.")};
        QString error;
        const auto v = calc(s("expression"), &error);
        if (!v) return Outcome{false, error};
        if (std::floor(*v) == *v && std::abs(*v) < 1e15) return Outcome{true, QString::number(qint64(*v))};
        return Outcome{true, QString::number(*v, 'g', 15)};
    }
    if (name == QLatin1String("current_time")) {
        const QDateTime now = QDateTime::currentDateTime();
        const int offset = now.offsetFromUtc();
        const QString utc = QStringLiteral("UTC%1%2:%3").arg(offset < 0 ? '-' : '+').arg(std::abs(offset) / 3600, 2, 10, QLatin1Char('0'))
                                .arg(std::abs(offset) % 3600 / 60, 2, 10, QLatin1Char('0'));
        return Outcome{true, QLocale(QLocale::English).toString(now, QStringLiteral("dddd, MMMM d, yyyy, HH:mm")) + QStringLiteral(" (%1)").arg(utc)};
    }
    if (name == QLatin1String("read_web_page"))
        return readPage(s("url"));
    if (name == QLatin1String("list_files") || name == QLatin1String("read_file") || name == QLatin1String("search_files")) {
        if (projectDir.isEmpty()) return Outcome{false, QStringLiteral("No project folder is chosen.")};
        if (name == QLatin1String("list_files")) return list(projectDir, s("path"));
        if (name == QLatin1String("read_file")) return read(projectDir, s("path"), args.value(QLatin1String("start_line")).toInt(1));
        return search(projectDir, s("text"));
    }
    return std::nullopt;
}

QString textOf(const QString &html)
{
    QString out;
    const QString lower = html.toLower();
    qsizetype i = 0;
    while (i < html.size()) {
        if (html[i] == '<') {
            for (const char *skip : {"script", "style"}) {
                if (lower.mid(i, qsizetype(strlen(skip)) + 1) == QLatin1Char('<') + QLatin1String(skip)) {
                    const qsizetype end = lower.indexOf(QStringLiteral("</%1>").arg(QLatin1String(skip)), i);
                    if (end >= 0) i = end;
                }
            }
            const qsizetype end = html.indexOf('>', i);
            if (end < 0) break;
            i = end + 1;
            out += QLatin1Char(' ');
        } else {
            qsizetype next = html.indexOf('<', i);
            if (next < 0) next = html.size();
            out += html.mid(i, next - i);
            i = next;
        }
    }
    out.replace(QLatin1String("&amp;"), QLatin1String("&")).replace(QLatin1String("&lt;"), QLatin1String("<"))
        .replace(QLatin1String("&gt;"), QLatin1String(">")).replace(QLatin1String("&quot;"), QLatin1String("\""))
        .replace(QLatin1String("&#39;"), QLatin1String("'")).replace(QLatin1String("&nbsp;"), QLatin1String(" "));
    return out.simplified();
}

QString overview(const QString &projectDir)
{
    const QString name = isContent(projectDir) ? QUrl::fromPercentEncoding(projectDir.section('/', -1).toUtf8()).section(':', -1).section('/', -1)
                                               : QFileInfo(projectDir).fileName();
    const QString top = list(projectDir, QString()).text;
    QString readme;
    for (const char *r : {"README.md", "README", "readme.md"}) {
        QFile f(projectDir + QLatin1Char('/') + QLatin1String(r));
        if (f.open(QIODevice::ReadOnly)) { readme = QString::fromUtf8(f.read(6000)).left(1500); break; }
    }
    return QStringLiteral("The project is %1. At its top:\n%2\n\nIts README begins:\n%3").arg(name, top, readme);
}

int entryCount(const QString &dir)
{
    if (!QFileInfo(dir).isDir()) return -1;
    return int(QDir(dir).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).size());
}

} // namespace Tools
