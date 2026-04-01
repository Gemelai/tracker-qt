#include "DirectoryModel.h"
#include "IconProvider.h"
#include "bpf/FsMonitor.h"
#include "app/TrackerApp.h"
#include "app/TrackerSettings.h"

#include <QDir>
#include <QDirIterator>
#include <QLocale>
#include <QCollator>
#include <algorithm>

DirectoryModel::DirectoryModel(QObject *parent)
    : QAbstractItemModel(parent)
{
    m_rootNode = new TreeNode;

    auto *provider = IconProvider::instance();

    // Connect to thumbnail provider for async thumbnail delivery
    connect(provider, &IconProvider::thumbnailReady,
            this, [this](const QString &path, const QPixmap &pixmap) {
        m_thumbnails[path] = pixmap;
        auto idx = indexForPath(path);
        if (idx.isValid())
            emit dataChanged(idx, idx, {Qt::DecorationRole, ThumbnailRole});
    });

    // Connect directory preview icons
    connect(provider, &IconProvider::directoryPreviewReady,
            this, [this](const QString &dirPath, const QPixmap &pixmap) {
        m_thumbnails[dirPath] = pixmap;
        auto idx = indexForPath(dirPath);
        if (idx.isValid())
            emit dataChanged(idx, idx, {Qt::DecorationRole, ThumbnailRole});
    });
}

DirectoryModel::~DirectoryModel()
{
    delete m_rootNode;
}

void DirectoryModel::clearTree()
{
    // Unwatch any expanded child directories
    if (auto *mon = TrackerApp::instance()->fsMonitor()) {
        std::function<void(TreeNode*)> unwatchAll = [&](TreeNode *node) {
            for (auto *child : node->children) {
                if (child->fileInfo.isDirectory() && child->expanded) {
                    mon->unwatchDirectory(child->fileInfo.path());
                    unwatchAll(child);
                }
            }
        };
        unwatchAll(m_rootNode);
    }
    qDeleteAll(m_rootNode->children);
    m_rootNode->children.clear();
}

void DirectoryModel::setRootPath(const QString &path)
{
    if (m_rootPath == path) return;

    // Unwatch old
    if (!m_rootPath.isEmpty()) {
        if (auto *mon = TrackerApp::instance()->fsMonitor())
            mon->unwatchDirectory(m_rootPath);
    }

    m_rootPath = path;
    populate();

    // Watch new
    if (auto *mon = TrackerApp::instance()->fsMonitor()) {
        mon->watchDirectory(m_rootPath);
        connect(mon, &FsMonitor::fileCreated, this, &DirectoryModel::onFileCreated, Qt::UniqueConnection);
        connect(mon, &FsMonitor::fileDeleted, this, &DirectoryModel::onFileDeleted, Qt::UniqueConnection);
        connect(mon, &FsMonitor::fileRenamed, this, &DirectoryModel::onFileRenamed, Qt::UniqueConnection);
        connect(mon, &FsMonitor::fileModified, this, &DirectoryModel::onFileModified, Qt::UniqueConnection);
    }
}

void DirectoryModel::populate()
{
    beginResetModel();
    clearTree();

    QDir dir(m_rootPath);
    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (m_showHidden)
        filters |= QDir::Hidden;

    QDirIterator it(m_rootPath, filters);
    while (it.hasNext()) {
        it.next();
        if (!passesFilter(it.fileInfo()))
            continue;
        auto *node = new TreeNode;
        node->fileInfo = FileInfo(it.fileInfo());
        node->parent = m_rootNode;
        m_rootNode->children.append(node);
    }

    sortNodes(m_rootNode->children);
    for (int i = 0; i < m_rootNode->children.size(); ++i)
        m_rootNode->children[i]->row = i;

    m_thumbnails.clear();
    endResetModel();
    requestThumbnails();
}

void DirectoryModel::requestThumbnails()
{
    auto *settings = TrackerApp::instance()->settings();
    if (settings && !settings->generateThumbnails())
        return;

    auto *provider = IconProvider::instance();
    for (auto *node : m_rootNode->children) {
        const auto &fi = node->fileInfo;
        if (fi.isDirectory()) {
            provider->requestDirectoryPreview(fi.path(), 48);
        } else if (fi.mimeTypeName().startsWith("image/")) {
            provider->requestThumbnail(fi.path(), 48);
        }
    }
}

bool DirectoryModel::passesFilter(const QFileInfo &fi) const
{
    if (!m_showHidden && fi.isHidden())
        return false;
    if (!m_nameFilter.isEmpty()) {
        if (!fi.fileName().contains(m_nameFilter, Qt::CaseInsensitive))
            return false;
    }
    return true;
}

void DirectoryModel::loadChildren(TreeNode *node)
{
    if (!node || !node->fileInfo.isDirectory() || node->childrenLoaded)
        return;

    node->childrenLoaded = true;

    QString dirPath = node->fileInfo.path();
    QDir::Filters filters = QDir::AllEntries | QDir::NoDotAndDotDot;
    if (m_showHidden)
        filters |= QDir::Hidden;

    QDirIterator it(dirPath, filters);
    while (it.hasNext()) {
        it.next();
        if (!passesFilter(it.fileInfo()))
            continue;
        auto *child = new TreeNode;
        child->fileInfo = FileInfo(it.fileInfo());
        child->parent = node;
        node->children.append(child);
    }

    sortNodes(node->children);
    for (int i = 0; i < node->children.size(); ++i)
        node->children[i]->row = i;
}

void DirectoryModel::watchNode(TreeNode *node)
{
    if (!node || !node->fileInfo.isDirectory()) return;
    if (auto *mon = TrackerApp::instance()->fsMonitor())
        mon->watchDirectory(node->fileInfo.path());
}

void DirectoryModel::unwatchNode(TreeNode *node)
{
    if (!node || !node->fileInfo.isDirectory()) return;
    if (auto *mon = TrackerApp::instance()->fsMonitor())
        mon->unwatchDirectory(node->fileInfo.path());

    // Also collapse and unwatch all expanded children recursively
    for (auto *child : node->children) {
        if (child->expanded) {
            child->expanded = false;
            unwatchNode(child);
        }
    }
}

QModelIndex DirectoryModel::index(int row, int col, const QModelIndex &parent) const
{
    if (col < 0 || col >= ColumnCount || row < 0)
        return {};

    TreeNode *parentNode = parent.isValid() ? nodeFromIndex(parent) : m_rootNode;
    if (!parentNode || row >= parentNode->children.size())
        return {};

    return createIndex(row, col, parentNode->children[row]);
}

QModelIndex DirectoryModel::parent(const QModelIndex &child) const
{
    if (!child.isValid())
        return {};

    TreeNode *node = nodeFromIndex(child);
    if (!node || !node->parent || node->parent == m_rootNode)
        return {};

    TreeNode *parentNode = node->parent;
    return createIndex(parentNode->row, 0, parentNode);
}

int DirectoryModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0)
        return 0;

    TreeNode *node = parent.isValid() ? nodeFromIndex(parent) : m_rootNode;
    if (!node)
        return 0;

    // For unexpanded directories, return 0 children (they haven't been loaded)
    // But for the root node, always return its children
    if (node != m_rootNode && node->fileInfo.isDirectory() && !node->expanded)
        return 0;

    return node->children.size();
}

int DirectoryModel::columnCount(const QModelIndex &) const
{
    return ColumnCount;
}

bool DirectoryModel::hasChildren(const QModelIndex &parent) const
{
    if (!parent.isValid())
        return m_rootNode->children.size() > 0;

    TreeNode *node = nodeFromIndex(parent);
    if (!node) return false;

    // Directories may have children even if not yet loaded
    if (node->fileInfo.isDirectory())
        return true;

    return !node->children.isEmpty();
}

bool DirectoryModel::canFetchMore(const QModelIndex &parent) const
{
    if (!parent.isValid())
        return false;

    TreeNode *node = nodeFromIndex(parent);
    if (!node) return false;

    return node->fileInfo.isDirectory() && !node->childrenLoaded;
}

void DirectoryModel::fetchMore(const QModelIndex &parent)
{
    if (!parent.isValid())
        return;

    TreeNode *node = nodeFromIndex(parent);
    if (!node || !node->fileInfo.isDirectory() || node->childrenLoaded)
        return;

    loadChildren(node);

    if (!node->children.isEmpty()) {
        beginInsertRows(parent, 0, node->children.size() - 1);
        endInsertRows();
    }
}

QVariant DirectoryModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return {};

    TreeNode *node = nodeFromIndex(index);
    if (!node)
        return {};

    const auto &fi = node->fileInfo;

    if (role == FileInfoRole) return QVariant::fromValue(fi.path());
    if (role == FilePathRole) return fi.path();
    if (role == MimeTypeRole) return fi.mimeTypeName();
    if (role == IsDirRole) return fi.isDirectory();
    if (role == TreeDepthRole) return depthOf(index);
    if (role == IsExpandedRole) return node->expanded;

    if (role == ThumbnailRole) {
        auto it = m_thumbnails.find(fi.path());
        if (it != m_thumbnails.end())
            return *it;
        return {};
    }

    if (role == Qt::DecorationRole && index.column() == Name) {
        // Return thumbnail as icon if available
        auto it = m_thumbnails.find(fi.path());
        if (it != m_thumbnails.end())
            return QIcon(*it);
        return fi.icon(48);
    }

    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        switch (index.column()) {
        case Name: return fi.name();
        case Size: return fi.isDirectory() ? QVariant("--") : QVariant(sizeString(fi.size()));
        case Modified: return fi.modified().toString("yyyy-MM-dd hh:mm");
        case Created: return fi.created().toString("yyyy-MM-dd hh:mm");
        case Kind: return fi.kindDescription();
        case Permissions: return fi.permissionsString();
        case Owner: return fi.owner();
        case Group: return fi.group();
        }
    }

    if (role == Qt::TextAlignmentRole) {
        if (index.column() == Size)
            return QVariant(Qt::AlignRight | Qt::AlignVCenter);
        return QVariant(Qt::AlignLeft | Qt::AlignVCenter);
    }

    return {};
}

QVariant DirectoryModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    switch (section) {
    case Name: return "Name";
    case Size: return "Size";
    case Modified: return "Modified";
    case Created: return "Created";
    case Kind: return "Kind";
    case Permissions: return "Permissions";
    case Owner: return "Owner";
    case Group: return "Group";
    }
    return {};
}

Qt::ItemFlags DirectoryModel::flags(const QModelIndex &index) const
{
    auto f = QAbstractItemModel::flags(index);
    if (index.column() == Name)
        f |= Qt::ItemIsEditable | Qt::ItemIsDragEnabled;
    f |= Qt::ItemIsDropEnabled;
    return f;
}

bool DirectoryModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role != Qt::EditRole || index.column() != Name || !index.isValid())
        return false;

    QString newName = value.toString().trimmed();
    if (newName.isEmpty()) return false;

    TreeNode *node = nodeFromIndex(index);
    if (!node) return false;

    auto &fi = node->fileInfo;
    QString oldPath = fi.path();
    QString newPath = fi.parentPath() + "/" + newName;

    if (QFile::rename(oldPath, newPath)) {
        node->fileInfo = FileInfo(newPath);
        emit dataChanged(index, index);
        return true;
    }
    return false;
}

void DirectoryModel::sortNodes(QVector<TreeNode*> &nodes)
{
    auto settings = TrackerApp::instance()->settings();
    bool foldersFirst = settings ? settings->sortFolderNamesFirst() : true;

    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::sort(nodes.begin(), nodes.end(),
        [&](const TreeNode *a, const TreeNode *b) -> bool {
            if (foldersFirst && a->fileInfo.isDirectory() != b->fileInfo.isDirectory())
                return a->fileInfo.isDirectory();

            int cmp = 0;
            switch (m_sortColumn) {
            case Name: cmp = collator.compare(a->fileInfo.name(), b->fileInfo.name()); break;
            case Size: cmp = (a->fileInfo.size() < b->fileInfo.size()) ? -1 : (a->fileInfo.size() > b->fileInfo.size() ? 1 : 0); break;
            case Modified: cmp = (a->fileInfo.modified() < b->fileInfo.modified()) ? -1 : (a->fileInfo.modified() > b->fileInfo.modified() ? 1 : 0); break;
            case Created: cmp = (a->fileInfo.created() < b->fileInfo.created()) ? -1 : (a->fileInfo.created() > b->fileInfo.created() ? 1 : 0); break;
            case Kind: cmp = collator.compare(a->fileInfo.kindDescription(), b->fileInfo.kindDescription()); break;
            case Permissions: cmp = collator.compare(a->fileInfo.permissionsString(), b->fileInfo.permissionsString()); break;
            case Owner: cmp = collator.compare(a->fileInfo.owner(), b->fileInfo.owner()); break;
            case Group: cmp = collator.compare(a->fileInfo.group(), b->fileInfo.group()); break;
            }
            return m_sortOrder == Qt::AscendingOrder ? cmp < 0 : cmp > 0;
        });

    for (int i = 0; i < nodes.size(); ++i)
        nodes[i]->row = i;
}

void DirectoryModel::sort(int column, Qt::SortOrder order)
{
    m_sortColumn = column;
    m_sortOrder = order;

    emit layoutAboutToBeChanged();

    // Sort root level
    sortNodes(m_rootNode->children);

    // Sort all expanded subtrees recursively
    std::function<void(TreeNode*)> sortRecursive = [&](TreeNode *node) {
        for (auto *child : node->children) {
            if (child->expanded && !child->children.isEmpty()) {
                sortNodes(child->children);
                sortRecursive(child);
            }
        }
    };
    sortRecursive(m_rootNode);

    emit layoutChanged();
}

DirectoryModel::TreeNode *DirectoryModel::nodeFromIndex(const QModelIndex &index) const
{
    if (!index.isValid())
        return nullptr;
    return static_cast<TreeNode*>(index.internalPointer());
}

FileInfo DirectoryModel::fileInfoAt(const QModelIndex &index) const
{
    TreeNode *node = nodeFromIndex(index);
    if (!node)
        return {};
    return node->fileInfo;
}

FileInfo DirectoryModel::fileInfoAt(int row) const
{
    // For backward compat: returns root-level item at row
    if (row < 0 || row >= m_rootNode->children.size())
        return {};
    return m_rootNode->children[row]->fileInfo;
}

QModelIndex DirectoryModel::indexForPath(const QString &path) const
{
    // Search root level first
    for (int i = 0; i < m_rootNode->children.size(); ++i) {
        if (m_rootNode->children[i]->fileInfo.path() == path)
            return createIndex(i, 0, m_rootNode->children[i]);
    }

    // Search expanded subtrees
    std::function<QModelIndex(TreeNode*)> search = [&](TreeNode *node) -> QModelIndex {
        for (int i = 0; i < node->children.size(); ++i) {
            auto *child = node->children[i];
            if (child->fileInfo.path() == path)
                return createIndex(i, 0, child);
            if (child->expanded) {
                auto result = search(child);
                if (result.isValid())
                    return result;
            }
        }
        return {};
    };
    return search(m_rootNode);
}

QModelIndex DirectoryModel::indexForName(const QString &name) const
{
    for (int i = 0; i < m_rootNode->children.size(); ++i) {
        if (m_rootNode->children[i]->fileInfo.name() == name)
            return createIndex(i, 0, m_rootNode->children[i]);
    }
    return {};
}

void DirectoryModel::setShowHidden(bool show)
{
    if (m_showHidden == show) return;
    m_showHidden = show;
    populate();
}

void DirectoryModel::setNameFilter(const QString &pattern)
{
    if (m_nameFilter == pattern) return;
    m_nameFilter = pattern;
    populate();
}

void DirectoryModel::refresh()
{
    populate();
}

void DirectoryModel::toggleExpanded(const QModelIndex &index)
{
    if (!index.isValid()) return;

    TreeNode *node = nodeFromIndex(index);
    if (!node || !node->fileInfo.isDirectory()) return;

    if (node->expanded) {
        // Collapse: remove children from view
        if (!node->children.isEmpty()) {
            beginRemoveRows(index, 0, node->children.size() - 1);
            node->expanded = false;
            endRemoveRows();
        } else {
            node->expanded = false;
        }
        unwatchNode(node);
    } else {
        // Expand: load children if needed, then show them
        if (!node->childrenLoaded)
            loadChildren(node);

        node->expanded = true;
        if (!node->children.isEmpty()) {
            beginInsertRows(index, 0, node->children.size() - 1);
            endInsertRows();
        }
        watchNode(node);
    }

    // Notify that this item's expanded state changed
    emit dataChanged(index, index, {IsExpandedRole});
}

bool DirectoryModel::isExpanded(const QModelIndex &index) const
{
    TreeNode *node = nodeFromIndex(index);
    return node ? node->expanded : false;
}

int DirectoryModel::depthOf(const QModelIndex &index) const
{
    TreeNode *node = nodeFromIndex(index);
    if (!node) return 0;

    int depth = 0;
    TreeNode *p = node->parent;
    while (p && p != m_rootNode) {
        ++depth;
        p = p->parent;
    }
    return depth;
}

DirectoryModel::TreeNode *DirectoryModel::findNodeForDir(TreeNode *root, const QString &dirPath) const
{
    if (!root) return nullptr;

    // Check if root itself matches
    if (root != m_rootNode && root->fileInfo.path() == dirPath)
        return root;

    // Check children recursively for expanded dirs
    for (auto *child : root->children) {
        if (child->fileInfo.isDirectory()) {
            if (child->fileInfo.path() == dirPath)
                return child;
            if (child->expanded) {
                auto *result = findNodeForDir(child, dirPath);
                if (result) return result;
            }
        }
    }
    return nullptr;
}

void DirectoryModel::onFileCreated(const QString &dir, const QString &name)
{
    // Handle root directory
    if (dir == m_rootPath) {
        QFileInfo fi(dir + "/" + name);
        if (!passesFilter(fi)) return;

        int row = m_rootNode->children.size();
        beginInsertRows({}, row, row);
        auto *node = new TreeNode;
        node->fileInfo = FileInfo(fi);
        node->parent = m_rootNode;
        node->row = row;
        m_rootNode->children.append(node);
        endInsertRows();
        return;
    }

    // Handle expanded subdirectories
    TreeNode *parentNode = findNodeForDir(m_rootNode, dir);
    if (!parentNode || !parentNode->expanded) return;

    QFileInfo fi(dir + "/" + name);
    if (!passesFilter(fi)) return;

    QModelIndex parentIdx = indexForPath(dir);
    int row = parentNode->children.size();
    beginInsertRows(parentIdx, row, row);
    auto *node = new TreeNode;
    node->fileInfo = FileInfo(fi);
    node->parent = parentNode;
    node->row = row;
    parentNode->children.append(node);
    endInsertRows();
}

void DirectoryModel::onFileDeleted(const QString &dir, const QString &name)
{
    if (dir == m_rootPath) {
        auto idx = indexForName(name);
        if (!idx.isValid()) return;

        beginRemoveRows({}, idx.row(), idx.row());
        TreeNode *node = m_rootNode->children.takeAt(idx.row());
        // Reassign row indices
        for (int i = idx.row(); i < m_rootNode->children.size(); ++i)
            m_rootNode->children[i]->row = i;
        delete node;
        endRemoveRows();
        return;
    }

    // Handle expanded subdirectories
    TreeNode *parentNode = findNodeForDir(m_rootNode, dir);
    if (!parentNode || !parentNode->expanded) return;

    for (int i = 0; i < parentNode->children.size(); ++i) {
        if (parentNode->children[i]->fileInfo.name() == name) {
            QModelIndex parentIdx = indexForPath(dir);
            beginRemoveRows(parentIdx, i, i);
            TreeNode *node = parentNode->children.takeAt(i);
            for (int j = i; j < parentNode->children.size(); ++j)
                parentNode->children[j]->row = j;
            delete node;
            endRemoveRows();
            return;
        }
    }
}

void DirectoryModel::onFileRenamed(const QString &dir, const QString &oldName, const QString &newName)
{
    if (dir == m_rootPath) {
        auto idx = indexForName(oldName);
        if (idx.isValid()) {
            TreeNode *node = nodeFromIndex(idx);
            if (node) {
                node->fileInfo = FileInfo(dir + "/" + newName);
                emit dataChanged(idx, createIndex(idx.row(), ColumnCount - 1, node));
            }
        }
        return;
    }

    // Handle expanded subdirectories
    TreeNode *parentNode = findNodeForDir(m_rootNode, dir);
    if (!parentNode || !parentNode->expanded) return;

    for (int i = 0; i < parentNode->children.size(); ++i) {
        if (parentNode->children[i]->fileInfo.name() == oldName) {
            auto *node = parentNode->children[i];
            node->fileInfo = FileInfo(dir + "/" + newName);
            QModelIndex idx = createIndex(i, 0, node);
            emit dataChanged(idx, createIndex(i, ColumnCount - 1, node));
            return;
        }
    }
}

void DirectoryModel::onFileModified(const QString &dir, const QString &name)
{
    if (dir == m_rootPath) {
        auto idx = indexForName(name);
        if (idx.isValid()) {
            TreeNode *node = nodeFromIndex(idx);
            if (node) {
                node->fileInfo.refresh();
                emit dataChanged(idx, createIndex(idx.row(), ColumnCount - 1, node));
            }
        }
        return;
    }

    // Handle expanded subdirectories
    TreeNode *parentNode = findNodeForDir(m_rootNode, dir);
    if (!parentNode || !parentNode->expanded) return;

    for (int i = 0; i < parentNode->children.size(); ++i) {
        if (parentNode->children[i]->fileInfo.name() == name) {
            auto *node = parentNode->children[i];
            node->fileInfo.refresh();
            QModelIndex idx = createIndex(i, 0, node);
            emit dataChanged(idx, createIndex(i, ColumnCount - 1, node));
            return;
        }
    }
}

QString DirectoryModel::sizeString(qint64 size)
{
    if (size < 1024) return QString::number(size) + " B";
    if (size < 1024 * 1024) return QString::number(size / 1024.0, 'f', 1) + " KiB";
    if (size < 1024 * 1024 * 1024) return QString::number(size / (1024.0 * 1024.0), 'f', 1) + " MiB";
    return QString::number(size / (1024.0 * 1024.0 * 1024.0), 'f', 1) + " GiB";
}
