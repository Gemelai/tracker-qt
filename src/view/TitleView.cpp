#include "TitleView.h"

TitleView::TitleView(Qt::Orientation orientation, QWidget *parent)
    : QHeaderView(orientation, parent)
{
    setSectionsMovable(true);
    setSectionsClickable(true);
    setStretchLastSection(true);
    setDefaultSectionSize(120);
    setSortIndicatorShown(true);
}
