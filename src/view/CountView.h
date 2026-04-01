#pragma once

#include <QLabel>

class CountView : public QLabel {
    Q_OBJECT
public:
    explicit CountView(QWidget *parent = nullptr);

public slots:
    void updateCount(int selected, int total);
};
