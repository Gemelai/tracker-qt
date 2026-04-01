#pragma once

#include <QDialog>
#include "QueryPredicate.h"

class QLineEdit;
class QComboBox;
class QVBoxLayout;

class QueryWindow : public QDialog {
    Q_OBJECT
public:
    explicit QueryWindow(QWidget *parent = nullptr);

    QueryPredicate predicate() const;

private slots:
    void onModeChanged(int index);
    void onSearch();

signals:
    void searchRequested(const QueryPredicate &predicate);

private:
    void setupNameMode();
    void setupAttributeMode();
    void setupFormulaMode();

    QComboBox *m_modeCombo;
    QWidget *m_modeWidget = nullptr;
    QVBoxLayout *m_layout;

    // Name mode
    QLineEdit *m_nameEdit = nullptr;

    // Formula mode
    QLineEdit *m_formulaEdit = nullptr;

    QueryPredicate m_predicate;
};
