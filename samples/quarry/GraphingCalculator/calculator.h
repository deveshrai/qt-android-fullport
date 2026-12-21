// The calculator's logic: the keypad, evaluation, Ans and the history.
#pragma once

#include <QObject>
#include <QQmlEngine>
#include <QStringList>

class Calculator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString expression READ expression WRITE setExpression NOTIFY expressionChanged)
    Q_PROPERTY(QString result READ result NOTIFY resultChanged)
    Q_PROPERTY(bool resultError READ resultError NOTIFY resultChanged)
    Q_PROPERTY(QString memo READ memo NOTIFY memoChanged)
    Q_PROPERTY(QStringList history READ history NOTIFY historyChanged)
    Q_PROPERTY(bool degrees READ degrees WRITE setDegrees NOTIFY degreesChanged)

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
    Q_INVOKABLE void keyPressed(const QString &label);
    // = or Enter: work out the expression.
    Q_INVOKABLE void evaluate();
    // Put an earlier calculation back in the expression field.
    Q_INVOKABLE void pickHistory(int index);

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
