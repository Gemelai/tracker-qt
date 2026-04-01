#pragma once

#include <QAbstractItemModel>
#include <QFileInfo>
#include <QPixmap>
#include <QHash>
#include "FileInfo.h"
#include "view/ViewModes.h"

class FsMonitor;

class DirectoryModel : public QAbstractItemModel {
    Q_OBJECT
public:
    enum Roles {
        FileInfoRole = Qt::UserRole + 1,
        FilePathRole,
        MimeTypeRole,
        IsDirRole,
        TreeDepthRole,
        IsExpandedRole,
        ThumbnailRole,
    };

    enum Column {
        Name = 0, Size, Modified, Created, Kind, Permissions, Owner, Group,
        ColumnCount
    };

    struct TreeNode {
        FileInfo fileInfo;
        QVector<TreeNode*> children;
        TreeNode *parent = nullptr;
        bool expanded = false;
        bool childrenLoaded = false;
        int row = 0; // row within parent's children list

        ~TreeNode() { qDeleteAll(children); }
    };

    explicit DirectoryModel(QObject *parent = nullptr);
    ~DirectoryModel() override;

    void setRootPath(const QString &path);
    QString rootPath() const { return m_rootPath; }

    // QAbstractItemModel interface
    QModelIndex index(int row, int col, const QModelIndex &parent = {}) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    void sort(int column, Qt::SortOrder order) override;

    bool hasChildren(const QModelIndex &parent = {}) const override;
    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;

    FileInfo fileInfoAt(const QModelIndex &index) const;
    FileInfo fileInfoAt(int row) const;
    QModelIndex indexForPath(const QString &path) const;
    QModelIndex indexForName(const QString &name) const;

    void setShowHidden(bool show);
    bool showHidden() const { return m_showHidden; }

    void setNameFilter(const QString &pattern);
    QString nameFilter() const { return m_nameFilter; }

    void refresh();

    // Tree expansion
    void toggleExpanded(const QModelIndex &index);
    bool isExpanded(const QModelIndex &index) const;
    int depthOf(const QModelIndex &index) const;

    // Get the TreeNode for an index
    TreeNode *nodeFromIndex(const QModelIndex &index) const;

public slots:
    void onFileCreated(const QString &dir, const QString &name);
    void onFileDeleted(const QString &dir, const QString &name);
    void onFileRenamed(const QString &dir, const QString &oldName, const QString &newName);
    void onFileModified(const QString &dir, const QString &name);

private:
    void populate();
    bool passesFilter(const QFileInfo &fi) const;
    static QString sizeString(qint64 size);
    void sortNodes(QVector<TreeNode*> &nodes);
    void clearTree();
    TreeNode *findNodeForDir(TreeNode *root, const QString &dirPath) const;
    void loadChildren(TreeNode *node);
    void watchNode(TreeNode *node);
    void unwatchNode(TreeNode *node);

    void requestThumbnails();

    QString m_rootPath;
    TreeNode *m_rootNode = nullptr; // invisible root; its children are the top-level items
    bool m_showHidden = false;
    QString m_nameFilter;
    int m_sortColumn = Name;
    Qt::SortOrder m_sortOrder = Qt::AscendingOrder;
    QHash<QString, QPixmap> m_thumbnails; // path -> thumbnail pixmap
};
