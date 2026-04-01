#include "QueryModel.h"
#include "LiveQuery.h"

QueryModel::QueryModel(LiveQuery *query, QObject *parent)
    : QAbstractListModel(parent), m_query(query)
{
    connect(query, &LiveQuery::resultAdded, this, &QueryModel::onResultAdded);
    connect(query, &LiveQuery::resultRemoved, this, &QueryModel::onResultRemoved);
    connect(query, &LiveQuery::resultsRefreshed, this, &QueryModel::onResultsRefreshed);

    m_files = query->results();
}

int QueryModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_files.size();
}

QVariant QueryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_files.size())
        return {};

    const auto &fi = m_files[index.row()];

    if (role == Qt::DisplayRole) return fi.name();
    if (role == Qt::DecorationRole) return fi.icon(16);
    if (role == Qt::ToolTipRole) return fi.path();

    return {};
}

FileInfo QueryModel::fileInfoAt(int row) const
{
    if (row < 0 || row >= m_files.size()) return {};
    return m_files[row];
}

void QueryModel::onResultAdded(const FileInfo &file)
{
    int row = m_files.size();
    beginInsertRows({}, row, row);
    m_files.append(file);
    endInsertRows();
}

void QueryModel::onResultRemoved(const QString &path)
{
    for (int i = 0; i < m_files.size(); ++i) {
        if (m_files[i].path() == path) {
            beginRemoveRows({}, i, i);
            m_files.removeAt(i);
            endRemoveRows();
            return;
        }
    }
}

void QueryModel::onResultsRefreshed()
{
    beginResetModel();
    m_files = m_query->results();
    endResetModel();
}
