#pragma once

#include <QDialog>

class QLabel;
class QTabWidget;

class InfoWindow : public QDialog {
    Q_OBJECT
public:
    explicit InfoWindow(const QString &path, QWidget *parent = nullptr);

private:
    void setupGeneralTab(QWidget *tab, const QString &path);
    void setupPermissionsTab(QWidget *tab, const QString &path);

    QString m_path;
    QLabel *m_iconLabel;
    QLabel *m_nameLabel;
};
