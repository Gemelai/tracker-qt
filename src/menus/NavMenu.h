#pragma once

#include <QMenu>

class NavMenu : public QMenu {
    Q_OBJECT
public:
    explicit NavMenu(const QString &dirPath, QWidget *parent = nullptr);

signals:
    void directorySelected(const QString &path);

private slots:
    void populate();
};
