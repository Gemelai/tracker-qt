#pragma once

#include <QObject>
#include <QIcon>
#include <QPixmap>
#include <QThreadPool>
#include <QSet>
#include "FileInfo.h"

class IconProvider : public QObject {
    Q_OBJECT
public:
    static IconProvider *instance();

    QIcon iconForFile(const FileInfo &info, int size = 48) const;
    QIcon iconForMimeType(const QString &mimeType, int size = 48) const;
    void requestThumbnail(const QString &path, int size);
    void requestDirectoryPreview(const QString &dirPath, int size);

signals:
    void thumbnailReady(const QString &path, const QPixmap &pixmap);
    void directoryPreviewReady(const QString &dirPath, const QPixmap &pixmap);

private:
    explicit IconProvider(QObject *parent = nullptr);
    QThreadPool m_thumbPool;
    QSet<QString> m_pendingThumbs;
    QSet<QString> m_pendingDirPreviews;
};
