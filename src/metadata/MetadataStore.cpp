#include "MetadataStore.h"
#include "MetadataSchema.h"
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QJsonDocument>
#include <QJsonArray>
#include <QMutexLocker>

MetadataStore::MetadataStore(QObject *parent)
    : QObject(parent)
{
    initDatabase();
}

MetadataStore::~MetadataStore()
{
    if (m_db)
        sqlite3_close(m_db);
}

MetadataStore *MetadataStore::instance()
{
    static MetadataStore *s_ptr = nullptr;
    if (!s_ptr) s_ptr = qobject_cast<MetadataStore *>(
        QCoreApplication::instance()->findChild<MetadataStore *>());
    return s_ptr;
}

void MetadataStore::initDatabase()
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    QString dbPath = dataDir + "/metadata.db";

    int rc = sqlite3_open(dbPath.toUtf8().constData(), &m_db);
    if (rc != SQLITE_OK) {
        qWarning("MetadataStore: failed to open database: %s", sqlite3_errmsg(m_db));
        return;
    }

    sqlite3_exec(m_db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);
    sqlite3_exec(m_db, "PRAGMA synchronous=NORMAL;", nullptr, nullptr, nullptr);

    char *err = nullptr;
    rc = sqlite3_exec(m_db, Schema::CreateTables, nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        qWarning("MetadataStore: schema creation failed: %s", err);
        sqlite3_free(err);
    }
}

bool MetadataStore::exec(const QString &sql)
{
    char *err = nullptr;
    int rc = sqlite3_exec(m_db, sql.toUtf8().constData(), nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        qWarning("MetadataStore SQL error: %s", err);
        sqlite3_free(err);
        return false;
    }
    return true;
}

sqlite3_stmt *MetadataStore::prepare(const QString &sql)
{
    sqlite3_stmt *stmt = nullptr;
    sqlite3_prepare_v2(m_db, sql.toUtf8().constData(), -1, &stmt, nullptr);
    return stmt;
}

ViewStateData MetadataStore::loadViewState(const QString &dirPath)
{
    QMutexLocker lock(&m_mutex);
    ViewStateData state;

    auto *stmt = prepare(
        "SELECT view_mode, icon_size, primary_sort, secondary_sort, reverse_sort, "
        "list_origin_x, list_origin_y, icon_origin_x, icon_origin_y, "
        "window_x, window_y, window_w, window_h, columns_json, background_image "
        "FROM directory_state WHERE path = ?");
    if (!stmt) return state;

    sqlite3_bind_text(stmt, 1, dirPath.toUtf8().constData(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        state.fromDatabase = true;
        state.viewMode = sqlite3_column_int(stmt, 0);
        state.iconSize = sqlite3_column_int(stmt, 1);
        state.primarySort = QString::fromUtf8((const char *)sqlite3_column_text(stmt, 2));
        state.secondarySort = QString::fromUtf8((const char *)sqlite3_column_text(stmt, 3));
        state.reverseSort = sqlite3_column_int(stmt, 4) != 0;
        state.listOrigin = {sqlite3_column_double(stmt, 5), sqlite3_column_double(stmt, 6)};
        state.iconOrigin = {sqlite3_column_double(stmt, 7), sqlite3_column_double(stmt, 8)};
        state.windowGeometry = {
            sqlite3_column_double(stmt, 9), sqlite3_column_double(stmt, 10),
            sqlite3_column_double(stmt, 11), sqlite3_column_double(stmt, 12)
        };

        const char *columnsJson = (const char *)sqlite3_column_text(stmt, 13);
        if (columnsJson) {
            auto doc = QJsonDocument::fromJson(QByteArray(columnsJson));
            if (doc.isArray()) {
                for (auto val : doc.array())
                    state.columns.append(ColumnDef::fromJson(val.toObject()));
            }
        }

        const char *bg = (const char *)sqlite3_column_text(stmt, 14);
        if (bg) state.backgroundImage = QString::fromUtf8(bg);
    }

    sqlite3_finalize(stmt);
    return state;
}

void MetadataStore::saveViewState(const QString &dirPath, const ViewStateData &state)
{
    QMutexLocker lock(&m_mutex);

    auto *stmt = prepare(
        "INSERT OR REPLACE INTO directory_state "
        "(path, view_mode, icon_size, primary_sort, secondary_sort, reverse_sort, "
        "list_origin_x, list_origin_y, icon_origin_x, icon_origin_y, "
        "window_x, window_y, window_w, window_h, columns_json, background_image) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    if (!stmt) return;

    sqlite3_bind_text(stmt, 1, dirPath.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, state.viewMode);
    sqlite3_bind_int(stmt, 3, state.iconSize);
    sqlite3_bind_text(stmt, 4, state.primarySort.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, state.secondarySort.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 6, state.reverseSort ? 1 : 0);
    sqlite3_bind_double(stmt, 7, state.listOrigin.x());
    sqlite3_bind_double(stmt, 8, state.listOrigin.y());
    sqlite3_bind_double(stmt, 9, state.iconOrigin.x());
    sqlite3_bind_double(stmt, 10, state.iconOrigin.y());
    sqlite3_bind_double(stmt, 11, state.windowGeometry.x());
    sqlite3_bind_double(stmt, 12, state.windowGeometry.y());
    sqlite3_bind_double(stmt, 13, state.windowGeometry.width());
    sqlite3_bind_double(stmt, 14, state.windowGeometry.height());

    QJsonArray colArray;
    for (auto &col : state.columns)
        colArray.append(col.toJson());
    QByteArray colJson = QJsonDocument(colArray).toJson(QJsonDocument::Compact);
    sqlite3_bind_text(stmt, 15, colJson.constData(), -1, SQLITE_TRANSIENT);

    sqlite3_bind_text(stmt, 16, state.backgroundImage.toUtf8().constData(), -1, SQLITE_TRANSIENT);

    sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    emit viewStateChanged(dirPath);
}

QPointF MetadataStore::poseLocation(const QString &filePath)
{
    QMutexLocker lock(&m_mutex);
    QPointF pos(-1, -1);

    auto *stmt = prepare("SELECT pose_x, pose_y FROM file_metadata WHERE path = ?");
    if (!stmt) return pos;

    sqlite3_bind_text(stmt, 1, filePath.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        pos.setX(sqlite3_column_double(stmt, 0));
        pos.setY(sqlite3_column_double(stmt, 1));
    }
    sqlite3_finalize(stmt);
    return pos;
}

void MetadataStore::setPoseLocation(const QString &filePath, QPointF pos)
{
    QMutexLocker lock(&m_mutex);

    auto *stmt = prepare("UPDATE file_metadata SET pose_x = ?, pose_y = ? WHERE path = ?");
    if (!stmt) return;

    sqlite3_bind_double(stmt, 1, pos.x());
    sqlite3_bind_double(stmt, 2, pos.y());
    sqlite3_bind_text(stmt, 3, filePath.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

bool MetadataStore::hasPoseLocation(const QString &filePath)
{
    QPointF pos = poseLocation(filePath);
    return pos.x() >= 0 && pos.y() >= 0;
}

void MetadataStore::indexFile(const QString &path, const QString &parentDir,
                              const QString &name, qint64 size, qint64 modified,
                              const QString &mimeType, bool isDir)
{
    QMutexLocker lock(&m_mutex);

    auto *stmt = prepare(
        "INSERT OR REPLACE INTO file_metadata "
        "(path, parent_dir, name, size, modified, mime_type, is_dir) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)");
    if (!stmt) return;

    sqlite3_bind_text(stmt, 1, path.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, parentDir.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, name.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 4, size);
    sqlite3_bind_int64(stmt, 5, modified);
    sqlite3_bind_text(stmt, 6, mimeType.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 7, isDir ? 1 : 0);

    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

void MetadataStore::removeFile(const QString &path)
{
    QMutexLocker lock(&m_mutex);
    auto *stmt = prepare("DELETE FROM file_metadata WHERE path = ?");
    if (!stmt) return;
    sqlite3_bind_text(stmt, 1, path.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

void MetadataStore::moveFile(const QString &oldPath, const QString &newPath)
{
    QMutexLocker lock(&m_mutex);
    auto *stmt = prepare("UPDATE file_metadata SET path = ? WHERE path = ?");
    if (!stmt) return;
    sqlite3_bind_text(stmt, 1, newPath.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, oldPath.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

QList<MetadataStore::QueryResult> MetadataStore::executeQuery(const QString &sqlWhere,
                                                               const QStringList &rootPaths)
{
    QMutexLocker lock(&m_mutex);
    QList<QueryResult> results;

    QString sql = "SELECT path, name, size, modified, mime_type, is_dir FROM file_metadata";
    QStringList conditions;

    if (!sqlWhere.isEmpty())
        conditions << "(" + sqlWhere + ")";

    if (!rootPaths.isEmpty()) {
        QStringList pathConds;
        for (auto &rp : rootPaths)
            pathConds << "parent_dir LIKE '" + rp + "%'";
        conditions << "(" + pathConds.join(" OR ") + ")";
    }

    if (!conditions.isEmpty())
        sql += " WHERE " + conditions.join(" AND ");

    auto *stmt = prepare(sql);
    if (!stmt) return results;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        QueryResult r;
        r.path = QString::fromUtf8((const char *)sqlite3_column_text(stmt, 0));
        r.name = QString::fromUtf8((const char *)sqlite3_column_text(stmt, 1));
        r.size = sqlite3_column_int64(stmt, 2);
        r.modified = sqlite3_column_int64(stmt, 3);
        r.mimeType = QString::fromUtf8((const char *)sqlite3_column_text(stmt, 4));
        r.isDir = sqlite3_column_int(stmt, 5) != 0;
        results.append(r);
    }

    sqlite3_finalize(stmt);
    return results;
}

int MetadataStore::saveQuery(const QString &name, const QString &predicate, int mode,
                              const QStringList &rootPaths, const QString &mimeFilter)
{
    QMutexLocker lock(&m_mutex);

    auto *stmt = prepare(
        "INSERT INTO live_queries (name, predicate, mode, root_paths, mime_filter, created) "
        "VALUES (?, ?, ?, ?, ?, strftime('%s','now'))");
    if (!stmt) return -1;

    sqlite3_bind_text(stmt, 1, name.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, predicate.toUtf8().constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, mode);
    QByteArray rp = QJsonDocument(QJsonArray::fromStringList(rootPaths)).toJson(QJsonDocument::Compact);
    sqlite3_bind_text(stmt, 4, rp.constData(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, mimeFilter.toUtf8().constData(), -1, SQLITE_TRANSIENT);

    sqlite3_step(stmt);
    int id = (int)sqlite3_last_insert_rowid(m_db);
    sqlite3_finalize(stmt);
    return id;
}

void MetadataStore::deleteQuery(int queryId)
{
    QMutexLocker lock(&m_mutex);
    auto *stmt = prepare("DELETE FROM live_queries WHERE id = ?");
    if (!stmt) return;
    sqlite3_bind_int(stmt, 1, queryId);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}
