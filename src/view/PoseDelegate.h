#pragma once

#include <QStyledItemDelegate>
#include "ViewModes.h"

class PoseDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit PoseDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;

    void setViewMode(ViewMode mode) { m_viewMode = mode; }
    void setIconSize(int size) { m_iconSize = size; }

private:
    void paintIconMode(QPainter *painter, const QStyleOptionViewItem &option,
                       const QModelIndex &index) const;
    void paintMiniIconMode(QPainter *painter, const QStyleOptionViewItem &option,
                           const QModelIndex &index) const;
    void paintListMode(QPainter *painter, const QStyleOptionViewItem &option,
                       const QModelIndex &index) const;

    ViewMode m_viewMode = ViewMode::List;
    int m_iconSize = 48;
};
