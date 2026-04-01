#include "FileOps.h"
#include "UndoManager.h"
#include "app/TrackerApp.h"

#include <KIO/CopyJob>
#include <KIO/DeleteJob>
#include <KIO/MkdirJob>
#include <KIO/Job>
#include <KJobWidgets>

FileOps::FileOps(QObject *parent) : QObject(parent) {}

FileOps *FileOps::instance()
{
    static FileOps s_instance;
    return &s_instance;
}

void FileOps::copyFiles(const QList<QUrl> &sources, const QUrl &dest)
{
    auto *job = KIO::copy(sources, dest);
    emit operationStarted("Copying files...");
    connect(job, &KJob::finished, this, [this](KJob *j) {
        emit operationFinished(j->error() == 0);
    });
}

void FileOps::moveFiles(const QList<QUrl> &sources, const QUrl &dest)
{
    auto *job = KIO::move(sources, dest);
    emit operationStarted("Moving files...");
    connect(job, &KJob::finished, this, [this](KJob *j) {
        emit operationFinished(j->error() == 0);
    });
}

void FileOps::trashFiles(const QList<QUrl> &sources)
{
    auto *job = KIO::trash(sources);
    emit operationStarted("Moving to Trash...");
    connect(job, &KJob::finished, this, [this](KJob *j) {
        emit operationFinished(j->error() == 0);
    });
}

void FileOps::deleteFiles(const QList<QUrl> &sources)
{
    auto *job = KIO::del(sources);
    emit operationStarted("Deleting files...");
    connect(job, &KJob::finished, this, [this](KJob *j) {
        emit operationFinished(j->error() == 0);
    });
}

void FileOps::rename(const QUrl &oldUrl, const QString &newName)
{
    QUrl newUrl = oldUrl.adjusted(QUrl::RemoveFilename);
    newUrl.setPath(newUrl.path() + newName);
    auto *job = KIO::move({oldUrl}, newUrl);
    connect(job, &KJob::finished, this, [this](KJob *j) {
        emit operationFinished(j->error() == 0);
    });
}

void FileOps::newFolder(const QUrl &parentDir, const QString &name)
{
    QUrl folderUrl = parentDir;
    folderUrl.setPath(folderUrl.path() + "/" + (name.isEmpty() ? "New Folder" : name));
    auto *job = KIO::mkdir(folderUrl);
    connect(job, &KJob::finished, this, [this](KJob *j) {
        emit operationFinished(j->error() == 0);
    });
}
