#include "MimeHelper.h"
#include <QFileInfo>

QMimeDatabase &MimeHelper::db()
{
    static QMimeDatabase s_db;
    return s_db;
}

QMimeType MimeHelper::mimeForFile(const QString &path)
{
    return db().mimeTypeForFile(path);
}

QMimeType MimeHelper::mimeForName(const QString &mimeTypeName)
{
    return db().mimeTypeForName(mimeTypeName);
}

QIcon MimeHelper::iconForMime(const QMimeType &mime)
{
    return QIcon::fromTheme(mime.iconName(),
           QIcon::fromTheme(mime.genericIconName(),
           QIcon::fromTheme("text-x-generic")));
}

QString MimeHelper::descriptionForMime(const QMimeType &mime)
{
    return mime.comment().isEmpty() ? mime.name() : mime.comment();
}

QStringList MimeHelper::allMimeTypes()
{
    QStringList result;
    for (auto &m : db().allMimeTypes())
        result.append(m.name());
    result.sort();
    return result;
}
