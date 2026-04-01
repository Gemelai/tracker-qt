#include "PoseView.h"
#include "PoseDelegate.h"
#include "TitleView.h"
#include "model/DirectoryModel.h"
#include "model/FileInfo.h"
#include "app/TrackerApp.h"
#include "metadata/MetadataStore.h"
#include "preview/MarkdownPreviewWidget.h"

#include <QPainter>
#include <QScrollBar>
#include <QTimer>
#include <QDrag>
#include <QMimeData>
#include <QMenu>
#include <QApplication>
#include <QKeyEvent>
#include <QUrl>
#include <QStorageInfo>
#include <QThreadPool>
#include <QCursor>
#include "fileops/FileOps.h"

#include <mdread.h>
#include <cstring>

PoseView::PoseView(QWidget *parent)
    : QAbstractItemView(parent)
{
    m_delegate = new PoseDelegate(this);
    setItemDelegate(m_delegate);

    m_rubberBand = new QRubberBand(QRubberBand::Rectangle, viewport());

    m_typeAheadTimer = new QTimer(this);
    m_typeAheadTimer->setSingleShot(true);
    m_typeAheadTimer->setInterval(1000);
    connect(m_typeAheadTimer, &QTimer::timeout, this, [this] {
        m_typeAheadText.clear();
    });

    m_previewWidget = new MarkdownPreviewWidget();  // top-level window, no parent
    m_hoverTimer = new QTimer(this);
    m_hoverTimer->setSingleShot(true);
    m_hoverTimer->setInterval(500);
    connect(m_hoverTimer, &QTimer::timeout, this, [this] {
        if (!m_hoverIndex.isValid()) return;
        auto *m = model();
        if (!m) return;

        QVariant mimeVar = m->data(m_hoverIndex, DirectoryModel::MimeTypeRole);
        QString mime = mimeVar.toString();
        if (mime != QLatin1String("text/markdown") && mime != QLatin1String("text/x-markdown")) {
            m_previewWidget->hidePreview();
            return;
        }

        QString path = m->data(m_hoverIndex, DirectoryModel::FilePathRole).toString();
        if (path.isEmpty()) return;

        // Capture the current hover index to detect staleness in the callback.
        // Use QPointer so the main-thread callback is safe if PoseView is destroyed
        // while the worker thread is in flight.
        QPersistentModelIndex capturedIndex = m_hoverIndex;
        auto *buf = new uint8_t[MarkdownPreviewWidget::kWidth * MarkdownPreviewWidget::kHeight];
        QPointer<PoseView> self = this;
        MarkdownPreviewWidget *preview = m_previewWidget;

        QThreadPool::globalInstance()->start([self, preview, buf, path, capturedIndex]() {
            bool ok = mdread_render_preview(
                path.toUtf8().constData(),
                MarkdownPreviewWidget::kWidth,
                MarkdownPreviewWidget::kHeight,
                buf);
            QMetaObject::invokeMethod(qApp, [self, preview, buf, ok, capturedIndex]() {
                if (self && ok && self->m_hoverIndex == capturedIndex && capturedIndex.isValid()) {
                    preview->setPixels(buf);
                    preview->showAt(QCursor::pos());
                }
                delete[] buf;
            }, Qt::QueuedConnection);
        });
    });

    setSelectionMode(ExtendedSelection);
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
    viewport()->setAcceptDrops(true);

    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    viewport()->setMouseTracking(true);
}

void PoseView::setViewMode(ViewMode mode)
{
    if (m_viewMode == mode) return;
    auto old = m_viewMode;
    m_viewMode = mode;
    m_delegate->setViewMode(mode);

    if (m_titleView) {
        m_titleView->setVisible(mode == ViewMode::List);
    }

    // Clear layout caches — each mode computes its own
    m_itemRects.clear();
    m_visibleIndices.clear();
    m_spatialPositions.clear();

    recalculateLayout();
    viewport()->update();
    emit viewModeChanged(old, mode);
}

void PoseView::setIconSize(int size)
{
    m_iconSize = size;
    m_delegate->setIconSize(size);
    recalculateLayout();
    viewport()->update();
}

DirectoryModel *PoseView::directoryModel() const
{
    return qobject_cast<DirectoryModel *>(model());
}

// --- Tree traversal helpers for list mode ---

void PoseView::buildVisibleTreeList()
{
    m_visibleIndices.clear();
    auto *dm = directoryModel();
    if (!dm) return;

    // Walk the tree depth-first, collecting visible (expanded) items
    std::function<void(const QModelIndex &parent)> walk = [&](const QModelIndex &parent) {
        int count = dm->rowCount(parent);
        for (int i = 0; i < count; ++i) {
            QModelIndex idx = dm->index(i, 0, parent);
            m_visibleIndices.append(idx);
            // If this is an expanded directory, recurse into it
            if (dm->isExpanded(idx)) {
                walk(idx);
            }
        }
    };
    walk(QModelIndex());
}

bool PoseView::hitDisclosureTriangle(const QPoint &viewportPos, const QModelIndex &idx) const
{
    if (m_viewMode != ViewMode::List) return false;
    auto *dm = directoryModel();
    if (!dm) return false;
    if (!idx.data(DirectoryModel::IsDirRole).toBool()) return false;

    QRect itemRect = visualRect(idx);
    int depth = dm->depthOf(idx);
    int indent = depth * kIndentPerLevel;
    // The triangle area is at the left of the item rect, after indentation
    QRect triangleRect(itemRect.left() + indent + 2,
                       itemRect.top() + (itemRect.height() - kDisclosureTriangleSize) / 2,
                       kDisclosureTriangleSize, kDisclosureTriangleSize);
    return triangleRect.contains(viewportPos);
}

// --- QAbstractItemView interface ---

QRect PoseView::visualRect(const QModelIndex &index) const
{
    if (!index.isValid())
        return {};

    if (m_viewMode == ViewMode::List) {
        // Find this index in the visible tree list
        for (int i = 0; i < m_visibleIndices.size(); ++i) {
            if (m_visibleIndices[i] == index ||
                (m_visibleIndices[i].row() == index.row() &&
                 m_visibleIndices[i].parent() == index.parent())) {
                if (i < m_itemRects.size()) {
                    QRect r = m_itemRects[i];
                    r.translate(-horizontalOffset(), -verticalOffset());
                    if (m_titleView)
                        r.translate(0, m_titleView->height());
                    return r;
                }
            }
        }
        return {};
    }

    // Icon / MiniIcon modes: use flat row index
    if (index.row() >= m_itemRects.size())
        return {};
    QRect r = m_itemRects[index.row()];
    r.translate(-horizontalOffset(), -verticalOffset());
    return r;
}

void PoseView::scrollTo(const QModelIndex &index, ScrollHint)
{
    QRect r = visualRect(index);
    if (r.isValid()) {
        if (r.top() < 0)
            verticalScrollBar()->setValue(verticalScrollBar()->value() + r.top());
        else if (r.bottom() > viewport()->height())
            verticalScrollBar()->setValue(verticalScrollBar()->value() + r.bottom() - viewport()->height());
    }
}

QModelIndex PoseView::indexAt(const QPoint &point) const
{
    QPoint p = point + QPoint(horizontalOffset(), verticalOffset());

    if (m_viewMode == ViewMode::List) {
        if (m_titleView)
            p -= QPoint(0, m_titleView->height());

        for (int i = 0; i < m_itemRects.size() && i < m_visibleIndices.size(); ++i) {
            if (m_itemRects[i].contains(p))
                return m_visibleIndices[i];
        }
        return {};
    }

    // Icon / MiniIcon: flat
    for (int i = 0; i < m_itemRects.size(); ++i) {
        if (m_itemRects[i].contains(p))
            return model() ? model()->index(i, 0) : QModelIndex();
    }
    return {};
}

QModelIndex PoseView::moveCursor(CursorAction action, Qt::KeyboardModifiers)
{
    if (!model()) return {};

    if (m_viewMode == ViewMode::List) {
        // Navigate the visible tree list
        auto sel = selectionModel()->currentIndex();
        int currentPos = -1;
        for (int i = 0; i < m_visibleIndices.size(); ++i) {
            if (m_visibleIndices[i] == sel ||
                (m_visibleIndices[i].row() == sel.row() &&
                 m_visibleIndices[i].parent() == sel.parent())) {
                currentPos = i;
                break;
            }
        }
        if (currentPos < 0 && !m_visibleIndices.isEmpty())
            currentPos = 0;

        int count = m_visibleIndices.size();
        if (count == 0) return {};

        switch (action) {
        case MoveUp: currentPos = currentPos - 1; break;
        case MoveDown: currentPos = currentPos + 1; break;
        case MoveHome: currentPos = 0; break;
        case MoveEnd: currentPos = count - 1; break;
        case MovePageUp:
            currentPos = qMax(0, currentPos - (viewport()->height() / itemSizeForMode().height()));
            break;
        case MovePageDown:
            currentPos = qMin(count - 1, currentPos + (viewport()->height() / itemSizeForMode().height()));
            break;
        default:
            // MoveLeft/MoveRight: treat as up/down in list mode
            if (action == MoveLeft) currentPos = currentPos - 1;
            else if (action == MoveRight) currentPos = currentPos + 1;
            break;
        }

        currentPos = qBound(0, currentPos, count - 1);
        return m_visibleIndices[currentPos];
    }

    // Icon / MiniIcon modes: flat navigation
    auto sel = selectionModel()->currentIndex();
    int row = sel.isValid() ? sel.row() : -1;
    int count = model()->rowCount();
    if (count == 0) return {};

    int perRow = itemsPerRow();

    switch (action) {
    case MoveUp:
        row = (m_viewMode == ViewMode::MiniIcon) ? row - perRow : row - 1;
        break;
    case MoveDown:
        row = (m_viewMode == ViewMode::MiniIcon) ? row + perRow : row + 1;
        break;
    case MoveLeft:
        row = row - 1;
        break;
    case MoveRight:
        row = row + 1;
        break;
    case MoveHome:
        row = 0;
        break;
    case MoveEnd:
        row = count - 1;
        break;
    case MovePageUp:
        row = qMax(0, row - (viewport()->height() / itemSizeForMode().height()) * perRow);
        break;
    case MovePageDown:
        row = qMin(count - 1, row + (viewport()->height() / itemSizeForMode().height()) * perRow);
        break;
    default:
        break;
    }

    row = qBound(0, row, count - 1);
    return model()->index(row, 0);
}

int PoseView::horizontalOffset() const { return horizontalScrollBar()->value(); }
int PoseView::verticalOffset() const { return verticalScrollBar()->value(); }
bool PoseView::isIndexHidden(const QModelIndex &) const { return false; }

void PoseView::setSelection(const QRect &rect, QItemSelectionModel::SelectionFlags flags)
{
    QRect adjusted = rect.translated(horizontalOffset(), verticalOffset());
    if (m_viewMode == ViewMode::List && m_titleView)
        adjusted.translate(0, -m_titleView->height());

    QItemSelection selection;

    if (m_viewMode == ViewMode::List) {
        for (int i = 0; i < m_itemRects.size() && i < m_visibleIndices.size(); ++i) {
            if (m_itemRects[i].intersects(adjusted))
                selection.merge(QItemSelection(m_visibleIndices[i], m_visibleIndices[i]),
                               QItemSelectionModel::Select);
        }
    } else {
        for (int i = 0; i < m_itemRects.size(); ++i) {
            if (m_itemRects[i].intersects(adjusted))
                selection.merge(QItemSelection(model()->index(i, 0), model()->index(i, 0)),
                               QItemSelectionModel::Select);
        }
    }
    selectionModel()->select(selection, flags);
}

QRegion PoseView::visualRegionForSelection(const QItemSelection &sel) const
{
    QRegion region;
    for (auto &range : sel) {
        for (int i = range.top(); i <= range.bottom(); ++i) {
            QModelIndex idx = range.parent().isValid()
                ? model()->index(i, 0, range.parent())
                : model()->index(i, 0);
            region += visualRect(idx);
        }
    }
    return region;
}

// --- Painting ---

void PoseView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing);

    if (!model()) return;

    if (m_viewMode == ViewMode::List) {
        if (m_visibleIndices.isEmpty())
            buildVisibleTreeList();

        int titleOffset = m_titleView ? m_titleView->height() : 0;

        for (int i = 0; i < m_itemRects.size() && i < m_visibleIndices.size(); ++i) {
            QModelIndex idx = m_visibleIndices[i];
            if (!idx.isValid()) continue;
            QRect rect = m_itemRects[i];
            rect.translate(-horizontalOffset(), -verticalOffset() + titleOffset);

            if (!rect.intersects(viewport()->rect()))
                continue;

            QStyleOptionViewItem option;
            option.initFrom(this);
            option.rect = rect;
            option.state = QStyle::State_Enabled;

            if (selectionModel()->isSelected(idx))
                option.state |= QStyle::State_Selected;
            if (idx == selectionModel()->currentIndex())
                option.state |= QStyle::State_HasFocus;

            option.decorationSize = QSize(m_iconSize, m_iconSize);
            m_delegate->paint(&painter, option, idx);
        }
    } else {
        // Icon / MiniIcon modes
        for (int i = 0; i < m_itemRects.size() && i < model()->rowCount(); ++i) {
            QModelIndex idx = model()->index(i, 0);
            QRect rect = m_itemRects[i];
            rect.translate(-horizontalOffset(), -verticalOffset());

            if (!rect.intersects(viewport()->rect()))
                continue;

            QStyleOptionViewItem option;
            option.initFrom(this);
            option.rect = rect;
            option.state = QStyle::State_Enabled;

            if (selectionModel()->isSelected(idx))
                option.state |= QStyle::State_Selected;
            if (idx == selectionModel()->currentIndex())
                option.state |= QStyle::State_HasFocus;

            option.decorationSize = QSize(m_iconSize, m_iconSize);
            m_delegate->paint(&painter, option, idx);
        }
    }
}

void PoseView::resizeEvent(QResizeEvent *event)
{
    QAbstractItemView::resizeEvent(event);
    recalculateLayout();
}

// --- Mouse ---

// Helper: find the visible position of an index in the flattened list
int PoseView::visibleIndexPosition(const QModelIndex &idx) const
{
    if (m_viewMode == ViewMode::List) {
        for (int i = 0; i < m_visibleIndices.size(); ++i) {
            if (m_visibleIndices[i] == idx)
                return i;
        }
        return -1;
    }
    return idx.row();
}

void PoseView::mousePressEvent(QMouseEvent *event)
{
    m_hoverTimer->stop();
    m_previewWidget->hidePreview();

    QModelIndex idx = indexAt(event->pos());

    if (event->button() == Qt::LeftButton) {
        // Disclosure triangle in list mode
        if (m_viewMode == ViewMode::List && idx.isValid()) {
            if (hitDisclosureTriangle(event->pos(), idx)) {
                auto *dm = directoryModel();
                if (dm) {
                    dm->toggleExpanded(idx);
                    recalculateLayout();
                    viewport()->update();
                }
                return;
            }
        }

        if (idx.isValid()) {
            auto mods = event->modifiers();
            if (mods & Qt::ControlModifier) {
                selectionModel()->select(idx, QItemSelectionModel::Toggle);
                selectionModel()->setCurrentIndex(idx, QItemSelectionModel::NoUpdate);
            } else if (mods & Qt::ShiftModifier) {
                // Shift+click: select range in visual order
                QModelIndex anchor = selectionModel()->currentIndex();
                if (anchor.isValid()) {
                    int from = visibleIndexPosition(anchor);
                    int to = visibleIndexPosition(idx);
                    if (from >= 0 && to >= 0) {
                        if (from > to) std::swap(from, to);
                        QItemSelection sel;
                        if (m_viewMode == ViewMode::List) {
                            for (int i = from; i <= to && i < m_visibleIndices.size(); ++i)
                                sel.select(m_visibleIndices[i], m_visibleIndices[i]);
                        } else {
                            for (int i = from; i <= to; ++i)
                                sel.select(model()->index(i, 0), model()->index(i, 0));
                        }
                        selectionModel()->select(sel, QItemSelectionModel::ClearAndSelect);
                    }
                } else {
                    selectionModel()->select(idx, QItemSelectionModel::ClearAndSelect);
                    selectionModel()->setCurrentIndex(idx, QItemSelectionModel::NoUpdate);
                }
            } else {
                // Plain click
                if (!selectionModel()->isSelected(idx))
                    selectionModel()->select(idx, QItemSelectionModel::ClearAndSelect);
                selectionModel()->setCurrentIndex(idx, QItemSelectionModel::NoUpdate);
            }

            m_draggingPose = true;
            m_dragStartPos = event->pos();
            m_dragIndex = QPersistentModelIndex(idx);
        } else {
            // Empty space: clear and start rubber band
            selectionModel()->clearSelection();
            m_draggingRubberBand = true;
            m_rubberBandOrigin = event->pos();
            m_rubberBand->setGeometry(QRect(m_rubberBandOrigin, QSize()));
            m_rubberBand->show();
        }
        viewport()->update();
        return;
    }

    if (event->button() == Qt::RightButton) {
        if (idx.isValid() && !selectionModel()->isSelected(idx)) {
            selectionModel()->select(idx, QItemSelectionModel::ClearAndSelect);
            selectionModel()->setCurrentIndex(idx, QItemSelectionModel::NoUpdate);
            viewport()->update();
        }
        return;
    }
}

void PoseView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_draggingRubberBand) {
        QRect r = QRect(m_rubberBandOrigin, event->pos()).normalized();
        m_rubberBand->setGeometry(r);
        setSelection(r, QItemSelectionModel::ClearAndSelect);
        viewport()->update();
        return;
    }

    if (m_draggingPose && m_dragIndex.isValid()) {
        if ((event->pos() - m_dragStartPos).manhattanLength() > QApplication::startDragDistance()) {
            if (m_viewMode == ViewMode::Icon) {
                QPointF newPos = event->pos() + QPoint(horizontalOffset(), verticalOffset());
                setPoseLocation(QModelIndex(m_dragIndex), snapToGrid(newPos));
                recalculateLayout();
                viewport()->update();
                return;
            }
            startDrag(Qt::CopyAction | Qt::MoveAction);
            m_draggingPose = false;
        }
        return;
    }
    // Hover preview hit-test (only when not dragging)
    {
        QModelIndex hovered = indexAt(event->pos());
        if (QPersistentModelIndex(hovered) != m_hoverIndex) {
            m_hoverIndex = QPersistentModelIndex(hovered);
            m_hoverTimer->stop();
            m_previewWidget->hidePreview();
            if (hovered.isValid())
                m_hoverTimer->start();
        }
    }
    // Do NOT call QAbstractItemView::mouseMoveEvent — it has its own selection logic
}

void PoseView::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_draggingRubberBand) {
        m_rubberBand->hide();
        m_draggingRubberBand = false;
    }

    if (m_draggingPose && m_dragIndex.isValid() && event->button() == Qt::LeftButton) {
        if ((event->pos() - m_dragStartPos).manhattanLength() < QApplication::startDragDistance()) {
            if (!(event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier))) {
                selectionModel()->select(QModelIndex(m_dragIndex),
                    QItemSelectionModel::ClearAndSelect);
            }
        }
    }

    m_draggingPose = false;
    m_dragIndex = QPersistentModelIndex();
    viewport()->update();
}

void PoseView::leaveEvent(QEvent *event)
{
    Q_UNUSED(event);
    m_hoverTimer->stop();
    m_hoverIndex = QPersistentModelIndex();
    m_previewWidget->hidePreview();
}

void PoseView::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowDeactivate) {
        m_hoverTimer->stop();
        m_hoverIndex = QPersistentModelIndex();
        m_previewWidget->hidePreview();
    }
    QAbstractItemView::changeEvent(event);
}

void PoseView::mouseDoubleClickEvent(QMouseEvent *event)
{
    QModelIndex idx = indexAt(event->pos());
    if (!idx.isValid()) return;

    auto *dm = directoryModel();
    if (!dm) return;

    auto fi = dm->fileInfoAt(idx);
    if (fi.isDirectory())
        emit directoryActivated(fi.path());
    else
        emit fileActivated(fi.path());
}

void PoseView::keyPressEvent(QKeyEvent *event)
{
    // Handle left/right arrow for expand/collapse in list mode
    if (m_viewMode == ViewMode::List) {
        auto *dm = directoryModel();
        auto idx = selectionModel()->currentIndex();

        if (event->key() == Qt::Key_Right && idx.isValid() && dm) {
            if (idx.data(DirectoryModel::IsDirRole).toBool() && !dm->isExpanded(idx)) {
                dm->toggleExpanded(idx);
                recalculateLayout();
                viewport()->update();
                return;
            }
        }
        if (event->key() == Qt::Key_Left && idx.isValid() && dm) {
            if (idx.data(DirectoryModel::IsDirRole).toBool() && dm->isExpanded(idx)) {
                dm->toggleExpanded(idx);
                recalculateLayout();
                viewport()->update();
                return;
            }
        }
    }

    // Typeahead filtering
    if (!event->text().isEmpty() && event->text().at(0).isPrint()) {
        m_typeAheadText += event->text();
        m_typeAheadTimer->start();

        // Find first matching item
        if (model()) {
            for (int i = 0; i < model()->rowCount(); ++i) {
                QString name = model()->data(model()->index(i, 0)).toString();
                if (name.startsWith(m_typeAheadText, Qt::CaseInsensitive)) {
                    selectionModel()->setCurrentIndex(model()->index(i, 0),
                        QItemSelectionModel::ClearAndSelect);
                    scrollTo(model()->index(i, 0));
                    break;
                }
            }
        }
        return;
    }

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        auto idx = selectionModel()->currentIndex();
        if (idx.isValid()) {
            auto *dm = directoryModel();
            if (dm) {
                auto fi = dm->fileInfoAt(idx);
                if (fi.isDirectory())
                    emit directoryActivated(fi.path());
                else
                    emit fileActivated(fi.path());
            }
        }
        return;
    }

    if (event->key() == Qt::Key_Backspace && !m_typeAheadText.isEmpty()) {
        m_typeAheadText.chop(1);
        m_typeAheadTimer->start();
        return;
    }

    QAbstractItemView::keyPressEvent(event);
}

void PoseView::wheelEvent(QWheelEvent *event)
{
    // Smooth pixel-based scrolling instead of item-by-item
    int delta = event->angleDelta().y();
    int step = delta / 2; // ~60px per notch
    verticalScrollBar()->setValue(verticalScrollBar()->value() - step);
    event->accept();
}

// --- Drag and Drop ---

void PoseView::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->setDropAction(event->proposedAction());
        event->accept();
    }
}

void PoseView::dragMoveEvent(QDragMoveEvent *event)
{
    if (!event->mimeData()->hasUrls()) return;

    // Highlight drop target if hovering over a directory
    QModelIndex idx = indexAt(event->position().toPoint());
    if (idx.isValid()) {
        auto *dm = directoryModel();
        if (dm) {
            auto fi = dm->fileInfoAt(idx);
            if (fi.isDirectory()) {
                // Visual feedback: could highlight the row
                event->setDropAction(event->proposedAction());
                event->accept();
                return;
            }
        }
    }

    // Drop onto the current directory
    event->setDropAction(event->proposedAction());
    event->accept();
}

void PoseView::dropEvent(QDropEvent *event)
{
    if (!event->mimeData()->hasUrls()) return;

    auto *dm = directoryModel();
    if (!dm) return;

    QList<QUrl> urls = event->mimeData()->urls();

    // Determine destination: if dropped on a directory, use that; otherwise current dir
    QUrl destUrl = QUrl::fromLocalFile(dm->rootPath());
    QModelIndex idx = indexAt(event->position().toPoint());
    if (idx.isValid()) {
        auto fi = dm->fileInfoAt(idx);
        if (fi.isDirectory())
            destUrl = QUrl::fromLocalFile(fi.path());
    }

    // Don't drop onto self
    for (auto it = urls.begin(); it != urls.end();) {
        if (it->toLocalFile() == destUrl.toLocalFile() ||
            QFileInfo(it->toLocalFile()).absolutePath() == destUrl.toLocalFile())
            it = urls.erase(it);
        else
            ++it;
    }
    if (urls.isEmpty()) return;

    // Modifier keys determine action (Dolphin convention):
    //   Shift = move, Ctrl = copy, Ctrl+Shift = link, none = move (same device) or copy (cross device)
    auto mods = event->modifiers();
    if (mods & Qt::ShiftModifier && mods & Qt::ControlModifier) {
        // TODO: create symlinks
        event->acceptProposedAction();
    } else if (mods & Qt::ShiftModifier) {
        FileOps::instance()->moveFiles(urls, destUrl);
        event->setDropAction(Qt::MoveAction);
        event->accept();
    } else if (mods & Qt::ControlModifier) {
        FileOps::instance()->copyFiles(urls, destUrl);
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        // Default: move if same device, copy otherwise
        bool sameDevice = QStorageInfo(urls.first().toLocalFile()).device()
                       == QStorageInfo(destUrl.toLocalFile()).device();
        if (sameDevice) {
            FileOps::instance()->moveFiles(urls, destUrl);
            event->setDropAction(Qt::MoveAction);
        } else {
            FileOps::instance()->copyFiles(urls, destUrl);
            event->setDropAction(Qt::CopyAction);
        }
        event->accept();
    }
}

void PoseView::startDrag(Qt::DropActions)
{
    if (!selectionModel()) return;
    auto indexes = selectionModel()->selectedIndexes();
    if (indexes.isEmpty()) return;

    auto *dm = directoryModel();
    if (!dm) return;

    QList<QUrl> urls;
    for (auto &idx : indexes) {
        auto fi = dm->fileInfoAt(idx);
        if (fi.isValid() && !fi.path().isEmpty())
            urls.append(QUrl::fromLocalFile(fi.path()));
    }
    if (urls.isEmpty()) return;

    auto *drag = new QDrag(this);
    auto *mimeData = new QMimeData;
    mimeData->setUrls(urls);
    drag->setMimeData(mimeData);

    // Set drag pixmap from first selected item's icon
    auto firstFi = dm->fileInfoAt(indexes.first());
    drag->setPixmap(firstFi.icon(32).pixmap(32, 32));

    drag->exec(Qt::CopyAction | Qt::MoveAction | Qt::LinkAction);
}

void PoseView::contextMenuEvent(QContextMenuEvent *event)
{
    QModelIndex idx = indexAt(event->pos());
    emit contextMenuRequested(event->globalPos(), idx);
    event->accept();
}

// --- Layout ---

void PoseView::reset()
{
    m_hoverTimer->stop();
    m_hoverIndex = QPersistentModelIndex();
    m_previewWidget->hidePreview();

    QAbstractItemView::reset();
    m_visibleIndices.clear();
    m_itemRects.clear();
    recalculateLayout();
}

void PoseView::updateGeometries()
{
    QAbstractItemView::updateGeometries();
    recalculateLayout();
}

void PoseView::dataChanged(const QModelIndex &tl, const QModelIndex &br, const QList<int> &roles)
{
    QAbstractItemView::dataChanged(tl, br, roles);
    if (m_viewMode == ViewMode::List && roles.contains(DirectoryModel::IsExpandedRole)) {
        recalculateLayout();
    }
    viewport()->update();
}

void PoseView::rowsInserted(const QModelIndex &parent, int start, int end)
{
    QAbstractItemView::rowsInserted(parent, start, end);
    recalculateLayout();
}

void PoseView::rowsAboutToBeRemoved(const QModelIndex &parent, int start, int end)
{
    QAbstractItemView::rowsAboutToBeRemoved(parent, start, end);
    recalculateLayout();
}

void PoseView::selectionChanged(const QItemSelection &selected, const QItemSelection &deselected)
{
    QAbstractItemView::selectionChanged(selected, deselected);
    int selCount = selectionModel()->selectedIndexes().size();
    int total = model() ? model()->rowCount() : 0;
    emit selectionCountChanged(selCount, total);
    viewport()->update();
}

void PoseView::recalculateLayout()
{
    if (!model()) return;

    switch (m_viewMode) {
    case ViewMode::Icon: layoutIconMode(); break;
    case ViewMode::MiniIcon: layoutMiniIconMode(); break;
    case ViewMode::List: layoutListMode(); break;
    }

    verticalScrollBar()->setRange(0, qMax(0, m_totalSize.height() - viewport()->height()));
    horizontalScrollBar()->setRange(0, qMax(0, m_totalSize.width() - viewport()->width()));
    verticalScrollBar()->setPageStep(viewport()->height());
    horizontalScrollBar()->setPageStep(viewport()->width());
}

void PoseView::layoutIconMode()
{
    int count = model()->rowCount();
    m_itemRects.resize(count);

    int cellW = m_iconSize + 40;
    int cellH = m_iconSize + 30;
    int vpWidth = viewport()->width();
    int cols = qMax(1, vpWidth / (cellW + m_gridSpacing));

    for (int i = 0; i < count; ++i) {
        // Check for spatial positions
        auto it = m_spatialPositions.find(i);
        if (it != m_spatialPositions.end() && it->x() >= 0) {
            m_itemRects[i] = QRect(it->toPoint(), QSize(cellW, cellH));
        } else {
            int col = i % cols;
            int row = i / cols;
            int x = col * (cellW + m_gridSpacing) + m_gridSpacing;
            int y = row * (cellH + m_gridSpacing) + m_gridSpacing;
            m_itemRects[i] = QRect(x, y, cellW, cellH);
        }
    }

    // Calculate total size
    int maxX = 0, maxY = 0;
    for (auto &r : m_itemRects) {
        maxX = qMax(maxX, r.right());
        maxY = qMax(maxY, r.bottom());
    }
    m_totalSize = QSize(maxX + m_gridSpacing, maxY + m_gridSpacing);
}

void PoseView::layoutMiniIconMode()
{
    int count = model()->rowCount();
    m_itemRects.resize(count);

    int cellW = 200;
    int cellH = 20;
    int vpWidth = viewport()->width();
    int cols = qMax(1, vpWidth / cellW);

    for (int i = 0; i < count; ++i) {
        int col = i % cols;
        int row = i / cols;
        m_itemRects[i] = QRect(col * cellW, row * cellH, cellW, cellH);
    }

    int rows = (count + cols - 1) / cols;
    m_totalSize = QSize(cols * cellW, rows * cellH);
}

void PoseView::layoutListMode()
{
    // Build the flattened visible tree list
    buildVisibleTreeList();

    int count = m_visibleIndices.size();
    m_itemRects.resize(count);

    int rowHeight = qMax(20, fontMetrics().height() + 6);
    int width = viewport()->width();

    for (int i = 0; i < count; ++i) {
        m_itemRects[i] = QRect(0, i * rowHeight, width, rowHeight);
    }

    m_totalSize = QSize(width, count * rowHeight);
}

QPointF PoseView::findFreeSlot() const
{
    int cellW = m_iconSize + 40;
    int cellH = m_iconSize + 30;
    int vpWidth = viewport()->width();
    int cols = qMax(1, vpWidth / (cellW + m_gridSpacing));

    QSet<int> occupied;
    for (auto it = m_spatialPositions.begin(); it != m_spatialPositions.end(); ++it) {
        if (it->x() >= 0) {
            int col = (int)(it->x()) / (cellW + m_gridSpacing);
            int row = (int)(it->y()) / (cellH + m_gridSpacing);
            occupied.insert(row * cols + col);
        }
    }

    for (int slot = 0; ; ++slot) {
        if (!occupied.contains(slot)) {
            int col = slot % cols;
            int row = slot / cols;
            return QPointF(col * (cellW + m_gridSpacing) + m_gridSpacing,
                          row * (cellH + m_gridSpacing) + m_gridSpacing);
        }
    }
}

QPointF PoseView::snapToGrid(QPointF pos) const
{
    int cellW = m_iconSize + 40 + m_gridSpacing;
    int cellH = m_iconSize + 30 + m_gridSpacing;
    int x = qRound(pos.x() / cellW) * cellW + m_gridSpacing;
    int y = qRound(pos.y() / cellH) * cellH + m_gridSpacing;
    return {(qreal)qMax(m_gridSpacing, x), (qreal)qMax(m_gridSpacing, y)};
}

int PoseView::itemsPerRow() const
{
    QSize sz = itemSizeForMode();
    return qMax(1, viewport()->width() / (sz.width() + m_gridSpacing));
}

QSize PoseView::itemSizeForMode() const
{
    switch (m_viewMode) {
    case ViewMode::Icon: return {m_iconSize + 40, m_iconSize + 30};
    case ViewMode::MiniIcon: return {200, 20};
    case ViewMode::List: return {viewport()->width(), qMax(20, fontMetrics().height() + 6)};
    }
    return {100, 100};
}

void PoseView::setPoseLocation(const QModelIndex &index, QPointF pos)
{
    if (!index.isValid()) return;
    m_spatialPositions[index.row()] = pos;

    auto *dm = directoryModel();
    if (dm) {
        auto fi = dm->fileInfoAt(index);
        if (fi.isValid()) {
            if (auto *store = TrackerApp::instance()->metadataStore())
                store->setPoseLocation(fi.path(), pos);
        }
    }
}

QPointF PoseView::poseLocation(const QModelIndex &index) const
{
    auto it = m_spatialPositions.find(index.row());
    if (it != m_spatialPositions.end())
        return *it;
    return {-1, -1};
}

void PoseView::autoArrange()
{
    m_spatialPositions.clear();
    recalculateLayout();
    viewport()->update();
}

void PoseView::cleanUp()
{
    // Snap all items to grid
    for (int i = 0; i < m_itemRects.size(); ++i) {
        QPointF snapped = snapToGrid(m_itemRects[i].topLeft());
        m_spatialPositions[i] = snapped;
    }
    recalculateLayout();
    viewport()->update();
}

void PoseView::setTypeAheadFilter(const QString &text)
{
    m_typeAheadText = text;
}
