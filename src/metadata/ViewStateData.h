#pragma once

#include <QPointF>
#include <QRectF>
#include <QString>
#include <QList>
#include "ColumnDef.h"

struct ViewStateData {
    int viewMode = 1;       // 0=mini, 1=icon, 2=list
    int iconSize = 48;
    QString primarySort = "name";
    QString secondarySort;
    bool reverseSort = false;
    QPointF listOrigin;
    QPointF iconOrigin;
    QRectF windowGeometry = {-1, -1, 700, 500};
    QList<ColumnDef> columns;
    QString backgroundImage;

    bool fromDatabase = false;  // true only when loaded from a saved row

    bool hasWindowGeometry() const { return windowGeometry.x() >= 0; }
};
