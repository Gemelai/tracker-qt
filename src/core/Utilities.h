#pragma once

#include <QString>
#include <QUrl>

namespace Utils {
    QString humanReadableSize(qint64 bytes);
    QUrl pathToUrl(const QString &path);
    QString urlToPath(const QUrl &url);
    bool isImageFile(const QString &mimeType);
}
