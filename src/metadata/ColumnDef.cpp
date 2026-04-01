#include "ColumnDef.h"
#include <QJsonArray>
#include <QJsonDocument>

QJsonObject ColumnDef::toJson() const
{
    return {
        {"title", title},
        {"attrName", attrName},
        {"attrType", attrType},
        {"width", (double)width},
        {"alignment", (int)alignment},
        {"editable", editable},
        {"statField", statField},
    };
}

ColumnDef ColumnDef::fromJson(const QJsonObject &obj)
{
    ColumnDef c;
    c.title = obj["title"].toString();
    c.attrName = obj["attrName"].toString();
    c.attrType = obj["attrType"].toInt();
    c.width = (float)obj["width"].toDouble(120);
    c.alignment = (Qt::Alignment)obj["alignment"].toInt((int)Qt::AlignLeft);
    c.editable = obj["editable"].toBool();
    c.statField = obj["statField"].toBool(true);
    return c;
}

QList<ColumnDef> ColumnDef::defaultColumns()
{
    return {
        {"Name",        "name",     0, 250, Qt::AlignLeft,  true,  true},
        {"Size",        "size",     3, 80,  Qt::AlignRight, false, true},
        {"Modified",    "modified", 2, 150, Qt::AlignLeft,  false, true},
        {"Kind",        "kind",     0, 120, Qt::AlignLeft,  false, false},
        {"Permissions", "mode",     0, 90,  Qt::AlignLeft,  false, true},
    };
}
