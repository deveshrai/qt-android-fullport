#include "jshighlighter.h"

#include <QSet>

static QTextCharFormat colour(const QColor &color, bool italic = false)
{
    QTextCharFormat f;
    f.setForeground(color);
    f.setFontItalic(italic);
    return f;
}

JsHighlighter::JsHighlighter(QTextDocument *document)
    : QSyntaxHighlighter(document)
    , m_keyword(colour(QColor(0xc6, 0x78, 0xdd)))
    , m_string(colour(QColor(0x98, 0xc3, 0x79)))
    , m_number(colour(QColor(0xd1, 0x9a, 0x66)))
    , m_comment(colour(QColor(0x6b, 0x72, 0x80), true))
    , m_regex(colour(QColor(0x56, 0xb6, 0xc2)))
    , m_function(colour(QColor(0x61, 0xaf, 0xef)))
    , m_builtin(colour(QColor(0xe5, 0xc0, 0x7b)))
    , m_property(colour(QColor(0xe0, 0x6c, 0x75)))
    , m_interpolation(colour(QColor(0xd8, 0xdb, 0xe2)))
{
}

static bool isIdentStart(QChar c) { return c.isLetter() || c == QLatin1Char('_') || c == QLatin1Char('$'); }
static bool isIdent(QChar c) { return isIdentStart(c) || c.isDigit(); }

void JsHighlighter::highlightBlock(const QString &text)
{
    static const QSet<QString> keywords = {
        "async", "await", "break", "case", "catch", "class", "const", "continue", "debugger",
        "default", "delete", "do", "else", "export", "extends", "false", "finally", "for",
        "function", "if", "import", "in", "instanceof", "let", "new", "null", "of", "return",
        "static", "super", "switch", "this", "throw", "true", "try", "typeof", "undefined",
        "var", "void", "while", "yield", "get", "set"};
    static const QSet<QString> builtins = {
        "console", "Math", "JSON", "Object", "Array", "String", "Number", "Boolean", "Promise",
        "Date", "RegExp", "Error", "Map", "Set", "Symbol", "globalThis", "setTimeout",
        "parseInt", "parseFloat", "isNaN", "Infinity", "NaN"};

    const int n = text.size();
    int i = 0;
    int state = previousBlockState() < 0 ? Normal : previousBlockState();
    QChar lastSignificant; // decides whether '/' starts a regular expression

    auto stringEnd = [&](int from, QChar quote) {
        int j = from;
        while (j < n && text.at(j) != quote) {
            if (text.at(j) == QLatin1Char('\\'))
                ++j;
            ++j;
        }
        return qMin(n, j + 1);
    };
    // A template literal from i: colours it, with ${…} left plain; returns where it stops,
    // and whether it is still open at the end of the line.
    auto templateFrom = [&](int j, bool *open) {
        int start = j;
        *open = true;
        while (j < n) {
            const QChar c = text.at(j);
            if (c == QLatin1Char('\\')) {
                j += 2;
            } else if (c == QLatin1Char('`')) {
                setFormat(start, j + 1 - start, m_string);
                *open = false;
                return j + 1;
            } else if (c == QLatin1Char('$') && j + 1 < n && text.at(j + 1) == QLatin1Char('{')) {
                setFormat(start, j + 2 - start, m_string);
                int depth = 1, k = j + 2;
                while (k < n && depth) {
                    if (text.at(k) == QLatin1Char('{')) ++depth;
                    else if (text.at(k) == QLatin1Char('}')) --depth;
                    ++k;
                }
                setFormat(j + 2, k - 1 - (j + 2), m_interpolation);
                start = k - 1;
                j = k;
            } else {
                ++j;
            }
        }
        setFormat(start, n - start, m_string);
        return n;
    };

    if (state == InComment) {
        const int end = text.indexOf(QLatin1String("*/"));
        if (end < 0) {
            setFormat(0, n, m_comment);
            setCurrentBlockState(InComment);
            return;
        }
        setFormat(0, end + 2, m_comment);
        i = end + 2;
    } else if (state == InTemplate) {
        bool open = false;
        i = templateFrom(0, &open);
        if (open) {
            setCurrentBlockState(InTemplate);
            return;
        }
    }
    setCurrentBlockState(Normal);

    while (i < n) {
        const QChar c = text.at(i);
        if (c.isSpace()) {
            ++i;
            continue;
        }
        if (c == QLatin1Char('/') && i + 1 < n && text.at(i + 1) == QLatin1Char('/')) {
            setFormat(i, n - i, m_comment);
            return;
        }
        if (c == QLatin1Char('/') && i + 1 < n && text.at(i + 1) == QLatin1Char('*')) {
            const int end = text.indexOf(QLatin1String("*/"), i + 2);
            if (end < 0) {
                setFormat(i, n - i, m_comment);
                setCurrentBlockState(InComment);
                return;
            }
            setFormat(i, end + 2 - i, m_comment);
            i = end + 2;
            continue;
        }
        if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
            const int end = stringEnd(i + 1, c);
            setFormat(i, end - i, m_string);
            i = end;
            lastSignificant = c;
            continue;
        }
        if (c == QLatin1Char('`')) {
            bool open = false;
            i = templateFrom(i, &open);
            if (open) {
                setCurrentBlockState(InTemplate);
                return;
            }
            lastSignificant = c;
            continue;
        }
        if (c == QLatin1Char('/') && (lastSignificant.isNull() || QStringLiteral("(,=:[!&|?{};+-*%<>~^").contains(lastSignificant))) {
            int j = i + 1;
            bool inClass = false;
            while (j < n) {
                const QChar d = text.at(j);
                if (d == QLatin1Char('\\')) { j += 2; continue; }
                if (d == QLatin1Char('[')) inClass = true;
                else if (d == QLatin1Char(']')) inClass = false;
                else if (d == QLatin1Char('/') && !inClass) break;
                ++j;
            }
            if (j < n) {
                ++j;
                while (j < n && text.at(j).isLetter())
                    ++j;
                setFormat(i, j - i, m_regex);
                i = j;
                lastSignificant = QLatin1Char('/');
                continue;
            }
        }
        if (c.isDigit() || (c == QLatin1Char('.') && i + 1 < n && text.at(i + 1).isDigit())) {
            int j = i + 1;
            while (j < n && (text.at(j).isLetterOrNumber() || text.at(j) == QLatin1Char('.') || text.at(j) == QLatin1Char('_')))
                ++j;
            setFormat(i, j - i, m_number);
            i = j;
            lastSignificant = QLatin1Char('0');
            continue;
        }
        if (isIdentStart(c)) {
            int j = i + 1;
            while (j < n && isIdent(text.at(j)))
                ++j;
            const QString word = text.mid(i, j - i);
            int k = j;
            while (k < n && text.at(k) == QLatin1Char(' '))
                ++k;
            const bool call = k < n && text.at(k) == QLatin1Char('(');
            const bool afterDot = i > 0 && text.at(i - 1) == QLatin1Char('.');
            if (keywords.contains(word))
                setFormat(i, j - i, m_keyword);
            else if (call)
                setFormat(i, j - i, m_function);
            else if (afterDot)
                setFormat(i, j - i, m_property);
            else if (builtins.contains(word))
                setFormat(i, j - i, m_builtin);
            // A keyword like return or typeof can be followed by a regular expression.
            lastSignificant = keywords.contains(word) && word != QLatin1String("this")
                                  ? QLatin1Char('(')
                                  : QLatin1Char('a');
            i = j;
            continue;
        }
        lastSignificant = c;
        ++i;
    }
}
