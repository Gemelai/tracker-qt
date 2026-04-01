#pragma once

#include <QObject>
#include <QUrl>
#include <QList>

class UndoManager;

namespace KIO { class Job; class CopyJob; }

class FileOps : public QObject {
    Q_OBJECT
public:
    explicit FileOps(QObject *parent = nullptr);
    static FileOps *instance();

    void copyFiles(const QList<QUrl> &sources, const QUrl &dest);
    void moveFiles(const QList<QUrl> &sources, const QUrl &dest);
    void trashFiles(const QList<QUrl> &sources);
    void deleteFiles(const QList<QUrl> &sources);
    void rename(const QUrl &oldUrl, const QString &newName);
    void newFolder(const QUrl &parentDir, const QString &name = {});

signals:
    void operationStarted(const QString &description);
    void operationFinished(bool success);
};
