#pragma once

#include <QLineEdit>

class TextWidget : public QLineEdit {
    Q_OBJECT
public:
    explicit TextWidget(QWidget *parent = nullptr);

signals:
    void editingCancelled();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
};
