#pragma once

#include <QMenu>

class MountMenu : public QMenu {
    Q_OBJECT
public:
    explicit MountMenu(QWidget *parent = nullptr);

signals:
    void volumeSelected(const QString &mountPoint);

private slots:
    void populate();
};
