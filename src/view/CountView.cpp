#include "CountView.h"

CountView::CountView(QWidget *parent)
    : QLabel(parent)
{
    setContentsMargins(6, 2, 6, 2);
    updateCount(0, 0);
}

void CountView::updateCount(int selected, int total)
{
    if (selected > 0)
        setText(QString("%1 items, %2 selected").arg(total).arg(selected));
    else
        setText(QString("%1 items").arg(total));
}
