#pragma once

#include <QObject>
#include "QueryPredicate.h"
#include "model/FileInfo.h"

class LiveQuery : public QObject {
    Q_OBJECT
public:
    explicit LiveQuery(const QueryPredicate &predicate, QObject *parent = nullptr);

    void start();
    void stop();
    void refresh();
    QList<FileInfo> results() const { return m_results; }

signals:
    void resultAdded(const FileInfo &file);
    void resultRemoved(const QString &path);
    void resultsRefreshed();

private slots:
    void onFileCreated(const QString &dir, const QString &name);
    void onFileDeleted(const QString &dir, const QString &name);

private:
    void executeInitialQuery();

    QueryPredicate m_predicate;
    QList<FileInfo> m_results;
    QSet<QString> m_resultPaths;
    bool m_running = false;
};
