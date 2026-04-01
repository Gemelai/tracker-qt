#include "FsMonitor.h"
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

FsMonitor::FsMonitor(QObject *parent)
    : QObject(parent)
{
}

FsMonitor::~FsMonitor() = default;

bool FsMonitor::init()
{
    // TODO: Try BPF first if HAVE_BPF, fall back to inotify
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged,
            this, &FsMonitor::onDirectoryChanged);
    return true;
}

void FsMonitor::watchDirectory(const QString &path)
{
    if (m_dirContents.contains(path))
        return;

    m_watcher->addPath(path);

    // Snapshot current contents
    QSet<QString> entries;
    QDirIterator it(path, QDir::AllEntries | QDir::NoDotAndDotDot);
    while (it.hasNext()) {
        it.next();
        entries.insert(it.fileName());
    }
    m_dirContents[path] = entries;
}

void FsMonitor::unwatchDirectory(const QString &path)
{
    m_watcher->removePath(path);
    m_dirContents.remove(path);
}

bool FsMonitor::isWatching(const QString &path) const
{
    return m_dirContents.contains(path);
}

void FsMonitor::onDirectoryChanged(const QString &path)
{
    scanForChanges(path);
}

void FsMonitor::scanForChanges(const QString &dirPath)
{
    QSet<QString> current;
    QDirIterator it(dirPath, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    while (it.hasNext()) {
        it.next();
        current.insert(it.fileName());
    }

    const auto &previous = m_dirContents.value(dirPath);

    // Detect deletions
    for (const auto &name : previous) {
        if (!current.contains(name))
            emit fileDeleted(dirPath, name);
    }

    // Detect creations
    for (const auto &name : current) {
        if (!previous.contains(name))
            emit fileCreated(dirPath, name);
    }

    // Detect modifications for existing files
    for (const auto &name : current) {
        if (previous.contains(name)) {
            // QFileSystemWatcher fires on any change; we emit modified
            // for files that still exist. This is coarse but functional.
            emit fileModified(dirPath, name);
        }
    }

    m_dirContents[dirPath] = current;
}
