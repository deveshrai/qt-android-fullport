// Colours JavaScript as you type: keywords, strings and template literals (with their
// ${…}), numbers, comments, regular expressions, function names, built-ins and properties.
#pragma once

#include <QSyntaxHighlighter>
#include <QTextCharFormat>

class JsHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT
public:
    explicit JsHighlighter(QTextDocument *document);

protected:
    void highlightBlock(const QString &text) override;

private:
    enum State { Normal = 0, InComment = 1, InTemplate = 2 };
    QTextCharFormat m_keyword, m_string, m_number, m_comment, m_regex, m_function, m_builtin,
        m_property, m_interpolation;
};
