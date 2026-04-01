#pragma once

#include <QObject>
#include <QFileSystemWatcher>
#include <QHash>
#include <QSet>

class FsMonitor : public QObject {
    Q_OBJECT
public:
    explicit FsMonitor(QObject *parent = nullptr);
    ~FsMonitor() override;

    bool init();

    void watchDirectory(const QString &path);
    void unwatchDirectory(const QString &path);
    bool isWatching(const QString &path) const;

signals:
    void fileCreated(const QString &dirPath, const QString &name);
    void fileDeleted(const QString &dirPath, const QString &name);
    void fileRenamed(const QString &dirPath, const QString &oldName, const QString &newName);
    void fileModified(const QString &dirPath, const QString &name);
    void fileAttributeChanged(const QString &dirPath, const QString &name);

private slots:
    void onDirectoryChanged(const QString &path);

private:
    void scanForChanges(const QString &dirPath);

    QFileSystemWatcher *m_watcher = nullptr;
    // Cache: dirPath -> set of filenames last seen
    QHash<QString, QSet<QString>> m_dirContents;
};
