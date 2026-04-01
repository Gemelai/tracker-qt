#pragma once

#include <QAbstractListModel>
#include "model/FileInfo.h"

class LiveQuery;

class QueryModel : public QAbstractListModel {
    Q_OBJECT
public:
    explicit QueryModel(LiveQuery *query, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    FileInfo fileInfoAt(int row) const;

private slots:
    void onResultAdded(const FileInfo &file);
    void onResultRemoved(const QString &path);
    void onResultsRefreshed();

private:
    LiveQuery *m_query;
    QList<FileInfo> m_files;
};
