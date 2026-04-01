#include "PermissionsView.h"
#include "model/FileInfo.h"

#include <QGridLayout>
#include <QLabel>
#include <QCheckBox>
#include <QFileInfo>
#include <QFile>

PermissionsView::PermissionsView(const QString &path, QWidget *parent)
    : QWidget(parent), m_path(path)
{
    QFileInfo fi(path);
    auto p = fi.permissions();

    auto *grid = new QGridLayout(this);

    grid->addWidget(new QLabel(""), 0, 0);
    grid->addWidget(new QLabel("Read"), 0, 1);
    grid->addWidget(new QLabel("Write"), 0, 2);
    grid->addWidget(new QLabel("Execute"), 0, 3);

    grid->addWidget(new QLabel("Owner:"), 1, 0);
    m_ownerRead = new QCheckBox; m_ownerRead->setChecked(p & QFile::ReadOwner); grid->addWidget(m_ownerRead, 1, 1);
    m_ownerWrite = new QCheckBox; m_ownerWrite->setChecked(p & QFile::WriteOwner); grid->addWidget(m_ownerWrite, 1, 2);
    m_ownerExec = new QCheckBox; m_ownerExec->setChecked(p & QFile::ExeOwner); grid->addWidget(m_ownerExec, 1, 3);

    grid->addWidget(new QLabel("Group:"), 2, 0);
    m_groupRead = new QCheckBox; m_groupRead->setChecked(p & QFile::ReadGroup); grid->addWidget(m_groupRead, 2, 1);
    m_groupWrite = new QCheckBox; m_groupWrite->setChecked(p & QFile::WriteGroup); grid->addWidget(m_groupWrite, 2, 2);
    m_groupExec = new QCheckBox; m_groupExec->setChecked(p & QFile::ExeGroup); grid->addWidget(m_groupExec, 2, 3);

    grid->addWidget(new QLabel("Others:"), 3, 0);
    m_otherRead = new QCheckBox; m_otherRead->setChecked(p & QFile::ReadOther); grid->addWidget(m_otherRead, 3, 1);
    m_otherWrite = new QCheckBox; m_otherWrite->setChecked(p & QFile::WriteOther); grid->addWidget(m_otherWrite, 3, 2);
    m_otherExec = new QCheckBox; m_otherExec->setChecked(p & QFile::ExeOther); grid->addWidget(m_otherExec, 3, 3);

    grid->addWidget(new QLabel("Owner: " + fi.owner()), 4, 0, 1, 2);
    grid->addWidget(new QLabel("Group: " + fi.group()), 4, 2, 1, 2);

    for (auto *cb : {m_ownerRead, m_ownerWrite, m_ownerExec, m_groupRead, m_groupWrite, m_groupExec, m_otherRead, m_otherWrite, m_otherExec})
        connect(cb, &QCheckBox::toggled, this, &PermissionsView::onPermissionsChanged);
}

void PermissionsView::onPermissionsChanged()
{
    QFile::Permissions p;
    if (m_ownerRead->isChecked()) p |= QFile::ReadOwner | QFile::ReadUser;
    if (m_ownerWrite->isChecked()) p |= QFile::WriteOwner | QFile::WriteUser;
    if (m_ownerExec->isChecked()) p |= QFile::ExeOwner | QFile::ExeUser;
    if (m_groupRead->isChecked()) p |= QFile::ReadGroup;
    if (m_groupWrite->isChecked()) p |= QFile::WriteGroup;
    if (m_groupExec->isChecked()) p |= QFile::ExeGroup;
    if (m_otherRead->isChecked()) p |= QFile::ReadOther;
    if (m_otherWrite->isChecked()) p |= QFile::WriteOther;
    if (m_otherExec->isChecked()) p |= QFile::ExeOther;

    QFile::setPermissions(m_path, p);
}
