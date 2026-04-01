#include "TextWidget.h"
#include <QKeyEvent>

TextWidget::TextWidget(QWidget *parent)
    : QLineEdit(parent)
{
}

void TextWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        emit editingCancelled();
        return;
    }
    QLineEdit::keyPressEvent(event);
}

void TextWidget::focusOutEvent(QFocusEvent *event)
{
    QLineEdit::focusOutEvent(event);
    emit editingFinished();
}
