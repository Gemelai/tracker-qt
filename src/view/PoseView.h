#pragma once

#include <QAbstractItemView>
#include <QRubberBand>
#include "ViewModes.h"

class PoseDelegate;
class TitleView;
class DirectoryModel;
class MarkdownPreviewWidget;

class PoseView : public QAbstractItemView {
    Q_OBJECT
    Q_PROPERTY(ViewMode viewMode READ viewMode WRITE setViewMode)
public:
    explicit PoseView(QWidget *parent = nullptr);

    void setViewMode(ViewMode mode);
    ViewMode viewMode() const { return m_viewMode; }

    void setIconSize(int size);
    int iconSizeValue() const { return m_iconSize; }

    DirectoryModel *directoryModel() const;

    // QAbstractItemView interface
    QRect visualRect(const QModelIndex &index) const override;
    void scrollTo(const QModelIndex &index, ScrollHint hint = EnsureVisible) override;
    QModelIndex indexAt(const QPoint &point) const override;
    QModelIndex moveCursor(CursorAction action, Qt::KeyboardModifiers mods) override;
    int horizontalOffset() const override;
    int verticalOffset() const override;
    bool isIndexHidden(const QModelIndex &index) const override;
    void setSelection(const QRect &rect, QItemSelectionModel::SelectionFlags flags) override;
    QRegion visualRegionForSelection(const QItemSelection &sel) const override;

    // Spatial
    void setPoseLocation(const QModelIndex &index, QPointF pos);
    QPointF poseLocation(const QModelIndex &index) const;
    void autoArrange();
    void cleanUp();

    // Typeahead
    void setTypeAheadFilter(const QString &text);
    QString typeAheadFilter() const { return m_typeAheadText; }

    // Disclosure triangle geometry
    static constexpr int kDisclosureTriangleSize = 10;
    static constexpr int kIndentPerLevel = 20;

signals:
    void viewModeChanged(ViewMode oldMode, ViewMode newMode);
    void selectionCountChanged(int selected, int total);
    void directoryActivated(const QString &path);
    void fileActivated(const QString &path);
    void contextMenuRequested(const QPoint &globalPos, const QModelIndex &index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void startDrag(Qt::DropActions supportedActions) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

    void reset() override;
    void updateGeometries() override;
    void dataChanged(const QModelIndex &tl, const QModelIndex &br,
                     const QList<int> &roles = {}) override;
    void rowsInserted(const QModelIndex &parent, int start, int end) override;
    void rowsAboutToBeRemoved(const QModelIndex &parent, int start, int end) override;
    void selectionChanged(const QItemSelection &selected, const QItemSelection &deselected) override;

private:
    void recalculateLayout();
    void layoutIconMode();
    void layoutMiniIconMode();
    void layoutListMode();
    QPointF findFreeSlot() const;
    QPointF snapToGrid(QPointF pos) const;
    int itemsPerRow() const;
    QSize itemSizeForMode() const;

    // Tree traversal helpers for list mode
    void buildVisibleTreeList();
    bool hitDisclosureTriangle(const QPoint &viewportPos, const QModelIndex &idx) const;

    ViewMode m_viewMode = ViewMode::List;
    int m_iconSize = 48;
    PoseDelegate *m_delegate;
    TitleView *m_titleView = nullptr;

    QVector<QRect> m_itemRects;
    QHash<int, QPointF> m_spatialPositions;

    // For list mode: the flattened list of visible tree indices
    QVector<QModelIndex> m_visibleIndices;

    // Rubber band selection
    QRubberBand *m_rubberBand = nullptr;
    QPoint m_rubberBandOrigin;
    bool m_draggingRubberBand = false;

    // Spatial drag
    bool m_draggingPose = false;
    QPoint m_dragStartPos;
    QPersistentModelIndex m_dragIndex;
    int visibleIndexPosition(const QModelIndex &idx) const;

    // Typeahead
    QString m_typeAheadText;
    QTimer *m_typeAheadTimer = nullptr;

    // Markdown hover preview
    QTimer *m_hoverTimer = nullptr;
    QPersistentModelIndex m_hoverIndex;
    MarkdownPreviewWidget *m_previewWidget = nullptr;

    // Layout cache
    int m_gridSpacing = 10;
    QSize m_totalSize;
};
