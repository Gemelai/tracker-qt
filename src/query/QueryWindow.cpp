#include "QueryWindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>

QueryWindow::QueryWindow(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Find");
    setMinimumSize(500, 200);

    m_layout = new QVBoxLayout(this);

    // Mode selector
    auto *modeLayout = new QHBoxLayout;
    modeLayout->addWidget(new QLabel("Search by:"));
    m_modeCombo = new QComboBox;
    m_modeCombo->addItems({"Name", "Attribute", "Formula"});
    modeLayout->addWidget(m_modeCombo);
    modeLayout->addStretch();
    m_layout->addLayout(modeLayout);

    connect(m_modeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &QueryWindow::onModeChanged);

    // Default to name mode
    setupNameMode();

    // Search button
    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    auto *searchBtn = new QPushButton("Search");
    connect(searchBtn, &QPushButton::clicked, this, &QueryWindow::onSearch);
    buttonLayout->addWidget(searchBtn);
    m_layout->addLayout(buttonLayout);
}

void QueryWindow::onModeChanged(int index)
{
    if (m_modeWidget) {
        m_layout->removeWidget(m_modeWidget);
        delete m_modeWidget;
        m_modeWidget = nullptr;
    }

    switch (index) {
    case 0: setupNameMode(); break;
    case 1: setupAttributeMode(); break;
    case 2: setupFormulaMode(); break;
    }
}

void QueryWindow::setupNameMode()
{
    m_modeWidget = new QWidget;
    auto *layout = new QHBoxLayout(m_modeWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new QLabel("Name:"));
    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText("*.txt, document*, etc.");
    layout->addWidget(m_nameEdit);
    m_layout->insertWidget(1, m_modeWidget);
}

void QueryWindow::setupAttributeMode()
{
    m_modeWidget = new QWidget;
    auto *layout = new QVBoxLayout(m_modeWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new QLabel("Attribute query builder — coming soon"));
    m_layout->insertWidget(1, m_modeWidget);
}

void QueryWindow::setupFormulaMode()
{
    m_modeWidget = new QWidget;
    auto *layout = new QHBoxLayout(m_modeWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(new QLabel("SQL WHERE:"));
    m_formulaEdit = new QLineEdit;
    m_formulaEdit->setPlaceholderText("name LIKE '%.cpp' AND size > 1000");
    layout->addWidget(m_formulaEdit);
    m_layout->insertWidget(1, m_modeWidget);
}

QueryPredicate QueryWindow::predicate() const
{
    QueryPredicate pred;
    switch (m_modeCombo->currentIndex()) {
    case 0:
        pred.setMode(QueryPredicate::ByName);
        if (m_nameEdit)
            pred.setNamePattern(m_nameEdit->text());
        break;
    case 2:
        pred.setMode(QueryPredicate::ByFormula);
        if (m_formulaEdit)
            pred.setFormula(m_formulaEdit->text());
        break;
    default:
        break;
    }
    return pred;
}

void QueryWindow::onSearch()
{
    emit searchRequested(predicate());
    accept();
}
