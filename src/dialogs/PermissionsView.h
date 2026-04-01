#pragma once

#include <QWidget>

class QCheckBox;

class PermissionsView : public QWidget {
    Q_OBJECT
public:
    explicit PermissionsView(const QString &path, QWidget *parent = nullptr);

private slots:
    void onPermissionsChanged();

private:
    QString m_path;
    QCheckBox *m_ownerRead, *m_ownerWrite, *m_ownerExec;
    QCheckBox *m_groupRead, *m_groupWrite, *m_groupExec;
    QCheckBox *m_otherRead, *m_otherWrite, *m_otherExec;
};
