#include "composer.h"

#include "kit.h"

#include <QGuiApplication>
#include <QInputMethod>
#include <QKeyEvent>
#include <QTextBlock>

using kit::em;

Composer::Composer(QWidget *parent)
    : QPlainTextEdit(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setTabChangesFocus(true);
    connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged, this, [this] { updateGeometry(); });
}

QSize Composer::sizeHint() const
{
    // The document's height is in lines, wrapped ones counted.
    const int lines = qRound(document()->documentLayout()->documentSize().height());
    const int height = lines * fontMetrics().lineSpacing() + int(2 * document()->documentMargin()) + em(0.4);
    return {em(12), qBound(em(2.6), height, em(8))};
}

QSize Composer::minimumSizeHint() const { return {em(6), sizeHint().height()}; }

void Composer::keyPressEvent(QKeyEvent *event)
{
    const bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (enter && !(event->modifiers() & Qt::ShiftModifier) && !QGuiApplication::inputMethod()->isVisible())
        emit sent();
    else
        QPlainTextEdit::keyPressEvent(event);
}
