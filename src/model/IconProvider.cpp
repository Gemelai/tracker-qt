#include "IconProvider.h"
#include <QMimeDatabase>
#include <QIcon>
#include <QImage>
#include <QPixmapCache>
#include <QDir>
#include <QDirIterator>
#include <QPainter>

static QMimeDatabase s_mimeDb;

IconProvider::IconProvider(QObject *parent)
    : QObject(parent)
{
    m_thumbPool.setMaxThreadCount(2);
}

IconProvider *IconProvider::instance()
{
    static IconProvider s_instance;
    return &s_instance;
}

QIcon IconProvider::iconForFile(const FileInfo &info, int size) const
{
    Q_UNUSED(size);
    return info.icon(size);
}

QIcon IconProvider::iconForMimeType(const QString &mimeType, int size) const
{
    Q_UNUSED(size);
    auto mime = s_mimeDb.mimeTypeForName(mimeType);
    return QIcon::fromTheme(mime.iconName(),
           QIcon::fromTheme(mime.genericIconName(),
           QIcon::fromTheme("text-x-generic")));
}

void IconProvider::requestThumbnail(const QString &path, int size)
{
    if (m_pendingThumbs.contains(path))
        return;

    QString cacheKey = "thumb:" + path + ":" + QString::number(size);
    QPixmap cached;
    if (QPixmapCache::find(cacheKey, &cached)) {
        emit thumbnailReady(path, cached);
        return;
    }

    m_pendingThumbs.insert(path);
    auto *provider = this;
    m_thumbPool.start([provider, path, size, cacheKey] {
        QImage img(path);
        if (img.isNull()) {
            QMetaObject::invokeMethod(provider, [provider, path] {
                provider->m_pendingThumbs.remove(path);
            }, Qt::QueuedConnection);
            return;
        }

        QImage scaled = img.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);

        QMetaObject::invokeMethod(provider, [provider, path, scaled, cacheKey] {
            QPixmap pix = QPixmap::fromImage(scaled);
            QPixmapCache::insert(cacheKey, pix);
            provider->m_pendingThumbs.remove(path);
            emit provider->thumbnailReady(path, pix);
        }, Qt::QueuedConnection);
    });
}

void IconProvider::requestDirectoryPreview(const QString &dirPath, int size)
{
    if (m_pendingDirPreviews.contains(dirPath))
        return;

    QString cacheKey = "dirpreview:" + dirPath + ":" + QString::number(size);
    QPixmap cached;
    if (QPixmapCache::find(cacheKey, &cached)) {
        emit directoryPreviewReady(dirPath, cached);
        return;
    }

    m_pendingDirPreviews.insert(dirPath);
    auto *provider = this;

    // Background thread: scan directory and load images (no Qt GUI calls)
    m_thumbPool.start([provider, dirPath, size, cacheKey] {
        // Find first few image files
        QStringList imageFiles;
        QMimeDatabase mimeDb;
        QDirIterator it(dirPath, QDir::Files | QDir::NoDotAndDotDot);
        while (it.hasNext() && imageFiles.size() < 4) {
            it.next();
            auto mime = mimeDb.mimeTypeForFile(it.filePath());
            if (mime.name().startsWith("image/"))
                imageFiles.append(it.filePath());
        }

        // Count contents
        int fileCount = 0, dirCount = 0;
        QDirIterator countIt(dirPath, QDir::AllEntries | QDir::NoDotAndDotDot);
        while (countIt.hasNext()) {
            countIt.next();
            if (countIt.fileInfo().isDir()) dirCount++;
            else fileCount++;
        }

        // Load images in the thread (QImage is thread-safe)
        QVector<QImage> images;
        for (auto &path : imageFiles) {
            QImage img(path);
            if (!img.isNull())
                images.append(img.scaled(size / 2, size / 2, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }

        int total = fileCount + dirCount;

        // Compose on the main thread (QPainter/QPixmap/QIcon require it)
        QMetaObject::invokeMethod(provider, [provider, dirPath, size, cacheKey, images, total] {
            QPixmap canvas(size, size);
            canvas.fill(Qt::transparent);
            QPainter p(&canvas);
            p.setRenderHint(QPainter::Antialiasing);
            p.setRenderHint(QPainter::SmoothPixmapTransform);

            if (images.isEmpty()) {
                // Standard folder icon with count badge
                QIcon::fromTheme("folder").paint(&p, 0, 0, size, size);

                if (total > 0) {
                    QString badge = total > 99 ? "99+" : QString::number(total);
                    QFont font = p.font();
                    font.setPixelSize(size / 4);
                    font.setBold(true);
                    p.setFont(font);
                    QFontMetrics fm(font);
                    int bw = fm.horizontalAdvance(badge) + 6;
                    int bh = fm.height() + 2;
                    QRect badgeRect(size - bw - 1, size - bh - 1, bw, bh);
                    p.setBrush(QColor(80, 80, 80, 200));
                    p.setPen(Qt::NoPen);
                    p.drawRoundedRect(badgeRect, 3, 3);
                    p.setPen(Qt::white);
                    p.drawText(badgeRect, Qt::AlignCenter, badge);
                }
            } else if (images.size() == 1) {
                // Single image with folder badge
                const auto &img = images[0];
                int dx = (size - img.width()) / 2;
                int dy = (size - img.height()) / 2;
                p.drawImage(dx, dy, img);
                p.setPen(QPen(QColor(180, 180, 180), 1));
                p.drawRect(dx, dy, img.width() - 1, img.height() - 1);
                QIcon::fromTheme("folder").paint(&p, size - size/3, size - size/3, size/3, size/3);
            } else {
                // 2-4 images in a 2x2 grid
                int half = size / 2 - 1;
                for (int i = 0; i < images.size(); ++i) {
                    const auto &img = images[i];
                    int gx = (i % 2) * (half + 2);
                    int gy = (i / 2) * (half + 2);
                    int dx = gx + (half - img.width()) / 2;
                    int dy = gy + (half - img.height()) / 2;
                    p.drawImage(dx, dy, img);
                }
                p.setPen(QPen(QColor(180, 180, 180), 1));
                p.setBrush(Qt::NoBrush);
                p.drawRect(0, 0, size - 1, size - 1);
                p.drawLine(half + 1, 0, half + 1, size);
                if (images.size() > 2)
                    p.drawLine(0, half + 1, size, half + 1);
            }

            p.end();
            QPixmapCache::insert(cacheKey, canvas);
            provider->m_pendingDirPreviews.remove(dirPath);
            emit provider->directoryPreviewReady(dirPath, canvas);
        }, Qt::QueuedConnection);
    });
}
