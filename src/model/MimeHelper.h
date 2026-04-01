#pragma once

#include <QMimeDatabase>
#include <QMimeType>
#include <QIcon>
#include <QString>

class MimeHelper {
public:
    static QMimeType mimeForFile(const QString &path);
    static QMimeType mimeForName(const QString &mimeTypeName);
    static QIcon iconForMime(const QMimeType &mime);
    static QString descriptionForMime(const QMimeType &mime);
    static QStringList allMimeTypes();

private:
    static QMimeDatabase &db();
};
