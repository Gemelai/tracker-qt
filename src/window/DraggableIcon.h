#pragma once

#include <QLabel>

class DraggableIcon : public QLabel {
    Q_OBJECT
public:
    explicit DraggableIcon(const QString &path, QWidget *parent = nullptr);

    void setPath(const QString &path);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    QString m_path;
    QPoint m_dragStart;
};
