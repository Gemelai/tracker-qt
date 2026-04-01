#include "TrashManager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFileSystemWatcher>

TrashManager::TrashManager(QObject *parent) : QObject(parent) {}

void TrashManager::init()
{
    m_watcher = new QFileSystemWatcher(this);
    QString trash = trashPath() + "/files";
    QDir().mkpath(trash);
    m_watcher->addPath(trash);

    connect(m_watcher, &QFileSystemWatcher::directoryChanged,
            this, &TrashManager::onTrashChanged);
    onTrashChanged();
}

bool TrashManager::trashFull() const { return m_full; }

QString TrashManager::trashPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/Trash";
}

void TrashManager::onTrashChanged()
{
    QDir trashDir(trashPath() + "/files");
    bool full = !trashDir.isEmpty();
    if (full != m_full) {
        m_full = full;
        emit trashStateChanged(m_full);
    }
}
