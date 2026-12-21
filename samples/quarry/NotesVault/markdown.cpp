#include "markdown.h"

#include <QRegularExpression>
#include <QSet>
#include <QUrl>

namespace Markdown {

static const QRegularExpression &linkRe()
{
    static const QRegularExpression re(QStringLiteral("\\[\\[([^\\]|]+)(?:\\|([^\\]]+))?\\]\\]"));
    return re;
}

static const QRegularExpression &tagRe()
{
    // A tag starts a word: "#work", not "C#" or a heading's "# ".
    static const QRegularExpression re(QStringLiteral("(?<![\\w#/&])#([A-Za-z][\\w/-]*)"));
    return re;
}

// Calls f on each stretch of a line that is outside `code`.
template<typename F>
static QString outsideCode(const QString &line, F f)
{
    QString out;
    int i = 0;
    while (i < line.size()) {
        const int tick = line.indexOf(QLatin1Char('`'), i);
        if (tick < 0) {
            out += f(line.mid(i));
            break;
        }
        out += f(line.mid(i, tick - i));
        const int close = line.indexOf(QLatin1Char('`'), tick + 1);
        if (close < 0) {
            out += line.mid(tick);
            break;
        }
        out += line.mid(tick, close + 1 - tick);
        i = close + 1;
    }
    return out;
}

QString title(const QString &text, const QString &fallback)
{
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        if (line.startsWith(QLatin1String("# ")))
            return line.mid(2).trimmed();
    }
    return fallback;
}

QStringList tags(const QString &text)
{
    QStringList out;
    bool fence = false;
    for (const QString &line : text.split(QLatin1Char('\n'))) {
        if (line.trimmed().startsWith(QLatin1String("```"))) {
            fence = !fence;
            continue;
        }
        if (fence)
            continue;
        outsideCode(line, [&](const QString &part) {
            auto it = tagRe().globalMatch(part);
            while (it.hasNext()) {
                const QString t = it.next().captured(1).toLower();
                if (!out.contains(t))
                    out.append(t);
            }
            return part;
        });
    }
    return out;
}

QStringList links(const QString &text)
{
    QStringList out;
    auto it = linkRe().globalMatch(text);
    while (it.hasNext()) {
        const QString target = it.next().captured(1).trimmed();
        if (!out.contains(target))
            out.append(target);
    }
    return out;
}

QString forReading(const QString &text)
{
    static const QRegularExpression task(QStringLiteral("^(\\s*(?:[-*+]|\\d+\\.)\\s+)\\[( |x|X)\\]\\s"));
    QStringList lines = text.split(QLatin1Char('\n'));
    bool fence = false;
    for (int n = 0; n < lines.size(); ++n) {
        QString &line = lines[n];
        if (line.trimmed().startsWith(QLatin1String("```"))) {
            fence = !fence;
            continue;
        }
        if (fence)
            continue;
        QString prefix;
        const auto m = task.match(line);
        if (m.hasMatch()) {
            const bool done = m.captured(2) != QLatin1String(" ");
            prefix = m.captured(1) + QStringLiteral("[%1](task:%2) ").arg(done ? QStringLiteral("▣") : QStringLiteral("□")).arg(n);
            line = line.mid(m.capturedLength());
            if (done)
                line = QStringLiteral("~~") + line.trimmed() + QStringLiteral("~~");
        }
        line = prefix + outsideCode(line, [](const QString &part) {
            // [[Target|label]] → [label](note:Target)
            QString withLinks;
            int last = 0;
            auto it = linkRe().globalMatch(part);
            while (it.hasNext()) {
                const auto lm = it.next();
                withLinks += part.mid(last, lm.capturedStart() - last);
                const QString target = lm.captured(1).trimmed();
                const QString label = lm.captured(2).isEmpty() ? target.section(QLatin1Char('/'), -1)
                                                               : lm.captured(2).trimmed();
                withLinks += QStringLiteral("[%1](note:%2)")
                                 .arg(label, QString::fromLatin1(QUrl::toPercentEncoding(target)));
                last = lm.capturedEnd();
            }
            withLinks += part.mid(last);
            // #tag → [#tag](tag:tag)
            QString out;
            last = 0;
            auto tt = tagRe().globalMatch(withLinks);
            while (tt.hasNext()) {
                const auto tm = tt.next();
                out += withLinks.mid(last, tm.capturedStart() - last);
                out += QStringLiteral("[#%1](tag:%2)").arg(tm.captured(1), tm.captured(1).toLower());
                last = tm.capturedEnd();
            }
            return out + withLinks.mid(last);
        });
    }
    return lines.join(QLatin1Char('\n'));
}

QString plain(const QString &line)
{
    static const QRegularExpression lead(QStringLiteral("^\\s*(#+\\s+|>\\s*|[-*+]\\s+|\\d+\\.\\s+)?(\\[[ xX]\\]\\s+)?"));
    static const QRegularExpression mdLink(QStringLiteral("\\[([^\\]]*)\\]\\([^)]*\\)"));
    static const QRegularExpression marks(QStringLiteral("\\*\\*|__|~~|`|(?<!\\w)[*_]|[*_](?!\\w)"));
    QString s = line;
    s.remove(lead);
    QString out;
    int last = 0;
    auto it = linkRe().globalMatch(s);
    while (it.hasNext()) {
        const auto m = it.next();
        out += s.mid(last, m.capturedStart() - last);
        out += m.captured(2).isEmpty() ? m.captured(1).section(QLatin1Char('/'), -1) : m.captured(2);
        last = m.capturedEnd();
    }
    out += s.mid(last);
    out.replace(mdLink, QStringLiteral("\\1"));
    out.remove(marks);
    return out.trimmed();
}

QString renameLinks(const QString &text, const QString &oldName, const QString &newName)
{
    QString out;
    int last = 0;
    auto it = linkRe().globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        const QString target = m.captured(1).trimmed();
        const QString name = target.section(QLatin1Char('/'), -1);
        if (name.compare(oldName, Qt::CaseInsensitive) != 0)
            continue;
        const QString dir = target.contains(QLatin1Char('/')) ? target.section(QLatin1Char('/'), 0, -2) + QLatin1Char('/') : QString();
        out += text.mid(last, m.capturedStart() - last);
        out += QStringLiteral("[[") + dir + newName
               + (m.captured(2).isEmpty() ? QString() : QLatin1Char('|') + m.captured(2)) + QStringLiteral("]]");
        last = m.capturedEnd();
    }
    out += text.mid(last);
    return out;
}

} // namespace Markdown
