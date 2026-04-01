#pragma once

#include <QObject>
#include <QPointF>
#include <QMutex>
#include <sqlite3.h>
#include "ViewStateData.h"

class MetadataStore : public QObject {
    Q_OBJECT
public:
    explicit MetadataStore(QObject *parent = nullptr);
    ~MetadataStore() override;

    static MetadataStore *instance();

    // Directory state (spatial window persistence)
    ViewStateData loadViewState(const QString &dirPath);
    void saveViewState(const QString &dirPath, const ViewStateData &state);

    // Pose locations (icon positions in spatial mode)
    QPointF poseLocation(const QString &filePath);
    void setPoseLocation(const QString &filePath, QPointF pos);
    bool hasPoseLocation(const QString &filePath);

    // File metadata indexing
    void indexFile(const QString &path, const QString &parentDir,
                   const QString &name, qint64 size, qint64 modified,
                   const QString &mimeType, bool isDir);
    void removeFile(const QString &path);
    void moveFile(const QString &oldPath, const QString &newPath);

    // Query support
    struct QueryResult {
        QString path;
        QString name;
        qint64 size;
        qint64 modified;
        QString mimeType;
        bool isDir;
    };
    QList<QueryResult> executeQuery(const QString &sqlWhere, const QStringList &rootPaths = {});

    // Saved queries
    int saveQuery(const QString &name, const QString &predicate, int mode,
                  const QStringList &rootPaths, const QString &mimeFilter);
    void deleteQuery(int queryId);

signals:
    void viewStateChanged(const QString &dirPath);

private:
    void initDatabase();
    bool exec(const QString &sql);
    sqlite3_stmt *prepare(const QString &sql);

    sqlite3 *m_db = nullptr;
    QMutex m_mutex;
};
