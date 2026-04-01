#include "SelectionDialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>

SelectionDialog::SelectionDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Select");
    auto *layout = new QVBoxLayout(this);

    auto *row = new QHBoxLayout;
    row->addWidget(new QLabel("Pattern:"));
    m_patternEdit = new QLineEdit;
    m_patternEdit->setPlaceholderText("*.cpp");
    row->addWidget(m_patternEdit);
    layout->addLayout(row);

    m_invertCheck = new QCheckBox("Invert selection");
    layout->addWidget(m_invertCheck);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    auto *ok = new QPushButton("Select");
    auto *cancel = new QPushButton("Cancel");
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    buttons->addWidget(cancel);
    buttons->addWidget(ok);
    layout->addLayout(buttons);

    m_patternEdit->setFocus();
}

QString SelectionDialog::pattern() const { return m_patternEdit->text(); }
bool SelectionDialog::isInvert() const { return m_invertCheck->isChecked(); }
