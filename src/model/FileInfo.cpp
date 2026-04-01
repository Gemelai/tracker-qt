#include "FileInfo.h"
#include "metadata/MetadataStore.h"
#include <QMimeDatabase>
#include <QStandardPaths>
#include <QIcon>

static QMimeDatabase s_mimeDb;

FileInfo::FileInfo() : m_valid(false) {}

FileInfo::FileInfo(const QString &path)
    : m_info(path), m_valid(!path.isEmpty())
{
    if (m_valid) resolveMime();
}

FileInfo::FileInfo(const QFileInfo &qfi)
    : m_info(qfi), m_valid(true)
{
    resolveMime();
}

void FileInfo::resolveMime()
{
    if (m_info.isDir())
        m_mime = s_mimeDb.mimeTypeForName("inode/directory");
    else
        m_mime = s_mimeDb.mimeTypeForFile(m_info);
}

QString FileInfo::mimeTypeName() const
{
    return m_mime.name();
}

QString FileInfo::kindDescription() const
{
    if (m_info.isDir()) return "Folder";
    if (m_info.isSymLink()) return "Symbolic Link";
    return m_mime.comment().isEmpty() ? m_mime.name() : m_mime.comment();
}

QString FileInfo::permissionsString() const
{
    auto p = m_info.permissions();
    QString s;
    s += (p & QFile::ReadOwner)  ? 'r' : '-';
    s += (p & QFile::WriteOwner) ? 'w' : '-';
    s += (p & QFile::ExeOwner)   ? 'x' : '-';
    s += (p & QFile::ReadGroup)  ? 'r' : '-';
    s += (p & QFile::WriteGroup) ? 'w' : '-';
    s += (p & QFile::ExeGroup)   ? 'x' : '-';
    s += (p & QFile::ReadOther)  ? 'r' : '-';
    s += (p & QFile::WriteOther) ? 'w' : '-';
    s += (p & QFile::ExeOther)   ? 'x' : '-';
    return s;
}

bool FileInfo::isTrash() const
{
    static QString trashPath = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/Trash";
    return path().startsWith(trashPath);
}

QIcon FileInfo::icon(int size) const
{
    if (m_cachedIconSize != size || m_cachedIcon.isNull()) {
        m_cachedIcon = QIcon::fromTheme(m_mime.iconName(),
                       QIcon::fromTheme(m_mime.genericIconName(),
                       QIcon::fromTheme("text-x-generic")));
        m_cachedIconSize = size;
    }
    return m_cachedIcon;
}

void FileInfo::refresh()
{
    m_info.refresh();
    resolveMime();
    m_cachedIcon = QIcon();
    m_cachedIconSize = 0;
}

QPointF FileInfo::poseLocation() const
{
    if (auto *store = MetadataStore::instance())
        return store->poseLocation(path());
    return {-1, -1};
}

void FileInfo::setPoseLocation(QPointF p)
{
    if (auto *store = MetadataStore::instance())
        store->setPoseLocation(path(), p);
}

bool FileInfo::hasPoseLocation() const
{
    if (auto *store = MetadataStore::instance())
        return store->hasPoseLocation(path());
    return false;
}
