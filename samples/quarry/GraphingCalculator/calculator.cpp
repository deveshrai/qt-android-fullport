#include "calculator.h"

#include "expr.h"

#include <cmath>

namespace {

// What a key adds to the expression.
QString keyText(const QString &label)
{
    static const QStringList functions = {"sin", "cos", "tan", "asin", "acos", "atan", "ln", "log"};
    if (functions.contains(label))
        return label + '(';
    if (label == u"√")
        return QStringLiteral("√(");
    if (label == u"x²")
        return QStringLiteral("²");
    if (label == u"n!")
        return QStringLiteral("!");
    if (label == u"EXP")
        return QStringLiteral("×10^");
    if (label == u"Ans")
        return QStringLiteral("ans");
    return label;
}

// Keys that work on what's already there (so after a result they continue from it).
bool continues(const QString &text)
{
    static const QStringList ops = {"+", "−", "×", "÷", "^", "²", "!", "%"};
    return ops.contains(text);
}

std::u32string toU32(const QString &text)
{
    const QList<uint> ucs4 = text.toUcs4();
    return std::u32string(reinterpret_cast<const char32_t *>(ucs4.constData()), size_t(ucs4.size()));
}

} // namespace

Calculator::Calculator(QObject *parent)
    : QObject(parent)
{}

void Calculator::setExpression(const QString &text)
{
    if (text == m_expression)
        return;
    m_expression = text;
    emit expressionChanged();
}

QStringList Calculator::history() const
{
    QStringList items;
    for (const auto &[e, r] : m_history)
        items << e + " = " + r;
    return items;
}

void Calculator::setDegrees(bool degrees)
{
    if (degrees == m_degrees)
        return;
    m_degrees = degrees;
    emit degreesChanged();
    if (m_fresh)
        evaluate(); // show the result in the new unit
}

void Calculator::setResult(const QString &text, bool error)
{
    m_result = text;
    m_resultError = error;
    emit resultChanged();
}

void Calculator::keyPressed(const QString &label)
{
    QString text = m_expression;
    if (label == u"AC") {
        setExpression({});
        setResult(QStringLiteral("0"), false);
        m_fresh = false;
        return;
    }
    if (label == u"←" || label == u"⌫") { // backspace
        text.chop(1);
        m_fresh = false;
    } else if (label == u"=") {
        evaluate();
        return;
    } else if (label == u"Plot") {
        plotExpression();
        return;
    } else {
        const QString add = keyText(label);
        if (m_fresh) {
            text = continues(add) ? QStringLiteral("ans") : QString();
            m_fresh = false;
        }
        text += add;
    }
    setExpression(text);
}

void Calculator::evaluate()
{
    const QString text = m_expression.trimmed();
    const expr::Parsed parsed = expr::parse(toU32(text));
    if (!parsed.ok) {
        setResult(QString::fromStdString(parsed.error), true);
        return;
    }
    if (parsed.node.usesX() || parsed.node.usesY()) {
        setResult(tr("x and y are for graphs: press Plot"), true);
        return;
    }
    expr::Env env;
    env.ans = m_ans;
    env.degrees = m_degrees;
    const double v = parsed.node.eval(env);
    const QString shown = QString::fromStdString(expr::format(v));
    setResult(shown, !std::isfinite(v));
    if (std::isfinite(v)) {
        m_ans = v;
        m_memo = "Ans = " + shown;
        emit memoChanged();
    }
    m_history.prepend({text, shown});
    if (m_history.size() > 50)
        m_history.resize(50);
    emit historyChanged();
    m_fresh = true;
}

void Calculator::pickHistory(int index)
{
    if (index < 0 || index >= m_history.size())
        return;
    setExpression(m_history.at(index).first);
    m_fresh = false;
}

void Calculator::plotExpression()
{
    const QString text = m_expression.trimmed();
    const expr::Parsed parsed = expr::parse(toU32(text));
    if (!parsed.ok) {
        setResult(QString::fromStdString(parsed.error), true);
        return;
    }
    emit plotRequested(text, parsed.node.usesY());
}
