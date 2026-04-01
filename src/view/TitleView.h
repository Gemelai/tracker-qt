#pragma once

#include <QHeaderView>

class TitleView : public QHeaderView {
    Q_OBJECT
public:
    explicit TitleView(Qt::Orientation orientation = Qt::Horizontal, QWidget *parent = nullptr);
};
