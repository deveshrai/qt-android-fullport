// The calculator's logic: the keypad, evaluation, Ans and the history.
#pragma once

#include <QObject>
#include <QStringList>

class Calculator : public QObject
{
    Q_OBJECT

public:
    explicit Calculator(QObject *parent = nullptr);

    QString expression() const { return m_expression; }
    void setExpression(const QString &text);
    QString result() const { return m_result; }
    bool resultError() const { return m_resultError; }
    QString memo() const { return m_memo; }
    QStringList history() const;
    bool degrees() const { return m_degrees; }
    void setDegrees(bool degrees);

    // A key on the keypad, by its label.
    void keyPressed(const QString &label);
    // = or Enter: work out the expression.
    void evaluate();
    // Put an earlier calculation back in the expression field.
    void pickHistory(int index);

signals:
    void expressionChanged();
    void resultChanged();
    void memoChanged();
    void historyChanged();
    void degreesChanged();
    // Plot: the expression becomes a curve, or (with y in it) the surface.
    void plotRequested(const QString &text, bool surface);

private:
    void setResult(const QString &text, bool error);
    void plotExpression();

    QString m_expression;
    QString m_result = QStringLiteral("0");
    bool m_resultError = false;
    QString m_memo;
    bool m_degrees = true;
    double m_ans = 0;
    // A result is showing: the next digit starts afresh, the next operator works on it.
    bool m_fresh = false;
    // Earlier calculations, newest first: (expression, result).
    QList<QPair<QString, QString>> m_history;
};
