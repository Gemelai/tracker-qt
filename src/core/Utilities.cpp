#include "Utilities.h"
#include <QLocale>

namespace Utils {

QString humanReadableSize(qint64 bytes)
{
    return QLocale().formattedDataSize(bytes);
}

QUrl pathToUrl(const QString &path)
{
    return QUrl::fromLocalFile(path);
}

QString urlToPath(const QUrl &url)
{
    return url.toLocalFile();
}

bool isImageFile(const QString &mimeType)
{
    return mimeType.startsWith("image/");
}

} // namespace Utils
