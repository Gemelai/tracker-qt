#pragma once

#include <QString>
#include <QJsonObject>
#include <QList>
#include <Qt>

struct ColumnDef {
    QString title;
    QString attrName;   // "name", "size", "modified", etc.
    int attrType = 0;   // 0=string, 1=int, 2=date, 3=size
    float width = 120;
    Qt::Alignment alignment = Qt::AlignLeft;
    bool editable = false;
    bool statField = true;

    QJsonObject toJson() const;
    static ColumnDef fromJson(const QJsonObject &obj);
    static QList<ColumnDef> defaultColumns();
};
