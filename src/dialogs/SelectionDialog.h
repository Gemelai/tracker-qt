#pragma once

#include <QDialog>

class QLineEdit;
class QCheckBox;

class SelectionDialog : public QDialog {
    Q_OBJECT
public:
    explicit SelectionDialog(QWidget *parent = nullptr);

    QString pattern() const;
    bool isInvert() const;

private:
    QLineEdit *m_patternEdit;
    QCheckBox *m_invertCheck;
};
