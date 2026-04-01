#include "LiveQuery.h"
#include "app/TrackerApp.h"
#include "metadata/MetadataStore.h"
#include "bpf/FsMonitor.h"

LiveQuery::LiveQuery(const QueryPredicate &predicate, QObject *parent)
    : QObject(parent), m_predicate(predicate)
{
}

void LiveQuery::start()
{
    if (m_running) return;
    m_running = true;

    executeInitialQuery();

    // Connect to filesystem events for live updates
    auto *mon = TrackerApp::instance()->fsMonitor();
    if (mon) {
        connect(mon, &FsMonitor::fileCreated, this, &LiveQuery::onFileCreated);
        connect(mon, &FsMonitor::fileDeleted, this, &LiveQuery::onFileDeleted);
    }
}

void LiveQuery::stop()
{
    m_running = false;
    auto *mon = TrackerApp::instance()->fsMonitor();
    if (mon) {
        disconnect(mon, &FsMonitor::fileCreated, this, &LiveQuery::onFileCreated);
        disconnect(mon, &FsMonitor::fileDeleted, this, &LiveQuery::onFileDeleted);
    }
}

void LiveQuery::refresh()
{
    m_results.clear();
    m_resultPaths.clear();
    executeInitialQuery();
    emit resultsRefreshed();
}

void LiveQuery::executeInitialQuery()
{
    auto *store = TrackerApp::instance()->metadataStore();
    if (!store) return;

    auto results = store->executeQuery(m_predicate.toSqlWhere(), m_predicate.searchPaths());
    for (auto &r : results) {
        FileInfo fi(r.path);
        if (fi.isValid()) {
            m_results.append(fi);
            m_resultPaths.insert(r.path);
        }
    }
}

void LiveQuery::onFileCreated(const QString &dir, const QString &name)
{
    QString path = dir + "/" + name;
    if (m_resultPaths.contains(path)) return;

    // Re-evaluate predicate for this file
    auto *store = TrackerApp::instance()->metadataStore();
    if (!store) return;

    // Index the new file first
    FileInfo fi(path);
    if (!fi.isValid()) return;

    store->indexFile(path, dir, name, fi.size(),
                     fi.modified().toSecsSinceEpoch(),
                     fi.mimeTypeName(), fi.isDirectory());

    // Check if it matches
    auto results = store->executeQuery(
        m_predicate.toSqlWhere() + " AND path = '" + path + "'",
        m_predicate.searchPaths());

    if (!results.isEmpty()) {
        m_results.append(fi);
        m_resultPaths.insert(path);
        emit resultAdded(fi);
    }
}

void LiveQuery::onFileDeleted(const QString &dir, const QString &name)
{
    QString path = dir + "/" + name;
    if (!m_resultPaths.contains(path)) return;

    m_resultPaths.remove(path);
    m_results.erase(std::remove_if(m_results.begin(), m_results.end(),
        [&path](const FileInfo &fi) { return fi.path() == path; }),
        m_results.end());
    emit resultRemoved(path);
}
