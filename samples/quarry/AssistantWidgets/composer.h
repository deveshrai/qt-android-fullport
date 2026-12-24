// Where a message is written: as high as its text, up to a limit. Enter sends it; Shift+Enter
// starts a new line, as Enter does on a screen keyboard. In a form: a QPlainTextEdit promoted
// to Composer.
#pragma once

#include <QPlainTextEdit>

class Composer : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit Composer(QWidget *parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void sent();

protected:
    void keyPressEvent(QKeyEvent *event) override;
};
