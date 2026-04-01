#pragma once

#include <QWidget>

class QLineEdit;
class QPushButton;

class NavigatorBar : public QWidget {
    Q_OBJECT
public:
    explicit NavigatorBar(QWidget *parent = nullptr);

    void setPath(const QString &path);
    QString path() const;

signals:
    void pathActivated(const QString &path);

private slots:
    void onReturnPressed();

private:
    QLineEdit *m_pathEdit;
};
