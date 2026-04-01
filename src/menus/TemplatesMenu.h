#pragma once

#include <QMenu>

class TemplatesMenu : public QMenu {
    Q_OBJECT
public:
    explicit TemplatesMenu(QWidget *parent = nullptr);

signals:
    void templateSelected(const QString &templatePath);

private slots:
    void populate();
};
