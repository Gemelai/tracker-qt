#pragma once

#include <QFileInfo>
#include <QMimeType>
#include <QIcon>
#include <QPointF>
#include <QDateTime>

class FileInfo {
public:
    FileInfo();
    explicit FileInfo(const QString &path);
    explicit FileInfo(const QFileInfo &qfi);

    bool isValid() const { return m_valid; }
    QString path() const { return m_info.absoluteFilePath(); }
    QString name() const { return m_info.fileName(); }
    QString parentPath() const { return m_info.absolutePath(); }
    qint64 size() const { return m_info.size(); }
    QDateTime modified() const { return m_info.lastModified(); }
    QDateTime created() const { return m_info.birthTime(); }
    QMimeType mimeType() const { return m_mime; }
    QString mimeTypeName() const;
    QString kindDescription() const;
    QString permissionsString() const;
    QString owner() const { return m_info.owner(); }
    QString group() const { return m_info.group(); }

    bool isDirectory() const { return m_info.isDir(); }
    bool isSymLink() const { return m_info.isSymLink(); }
    bool isExecutable() const { return m_info.isExecutable(); }
    bool isHidden() const { return m_info.isHidden(); }
    bool isTrash() const;

    QIcon icon(int size = 48) const;
    const QFileInfo &qFileInfo() const { return m_info; }

    void refresh();

    // Spatial
    QPointF poseLocation() const;
    void setPoseLocation(QPointF p);
    bool hasPoseLocation() const;

private:
    void resolveMime();

    QFileInfo m_info;
    QMimeType m_mime;
    mutable QIcon m_cachedIcon;
    mutable int m_cachedIconSize = 0;
    bool m_valid = false;
};
