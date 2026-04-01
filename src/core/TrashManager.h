#pragma once

#include <QObject>

class QFileSystemWatcher;

class TrashManager : public QObject {
    Q_OBJECT
public:
    explicit TrashManager(QObject *parent = nullptr);

    void init();
    bool trashFull() const;
    QString trashPath() const;

signals:
    void trashStateChanged(bool full);

private slots:
    void onTrashChanged();

private:
    QFileSystemWatcher *m_watcher = nullptr;
    bool m_full = false;
};
