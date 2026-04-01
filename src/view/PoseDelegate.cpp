#include "PoseDelegate.h"
#include "PoseView.h"
#include "model/DirectoryModel.h"

#include <QPainter>
#include <QLineEdit>
#include <QApplication>
#include <QStyle>
#include <QPixmap>

PoseDelegate::PoseDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void PoseDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const
{
    switch (m_viewMode) {
    case ViewMode::Icon: paintIconMode(painter, option, index); break;
    case ViewMode::MiniIcon: paintMiniIconMode(painter, option, index); break;
    case ViewMode::List: paintListMode(painter, option, index); break;
    }
}

QSize PoseDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const
{
    switch (m_viewMode) {
    case ViewMode::Icon: return {m_iconSize + 40, m_iconSize + 30};
    case ViewMode::MiniIcon: return {200, 20};
    case ViewMode::List: return {-1, 22};
    }
    return {100, 100};
}

void PoseDelegate::paintIconMode(QPainter *painter, const QStyleOptionViewItem &option,
                                  const QModelIndex &index) const
{
    painter->save();

    QRect rect = option.rect;
    bool selected = option.state & QStyle::State_Selected;

    // Draw selection highlight
    if (selected) {
        painter->fillRect(rect, option.palette.highlight());
    }

    // Draw icon or thumbnail centered at top
    QRect iconRect(rect.center().x() - m_iconSize / 2, rect.top() + 4, m_iconSize, m_iconSize);

    QPixmap thumb = index.data(DirectoryModel::ThumbnailRole).value<QPixmap>();
    if (!thumb.isNull()) {
        // Draw thumbnail with a subtle border
        QPixmap scaled = thumb.scaled(m_iconSize, m_iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        int dx = iconRect.x() + (m_iconSize - scaled.width()) / 2;
        int dy = iconRect.y() + (m_iconSize - scaled.height()) / 2;
        painter->drawPixmap(dx, dy, scaled);

        // Light border around thumbnail
        painter->setPen(QPen(option.palette.mid().color(), 1));
        painter->drawRect(dx, dy, scaled.width() - 1, scaled.height() - 1);
    } else {
        QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
        icon.paint(painter, iconRect);
    }

    // Draw name centered below icon
    QString name = index.data(Qt::DisplayRole).toString();
    QRect textRect(rect.left() + 2, iconRect.bottom() + 2, rect.width() - 4, rect.bottom() - iconRect.bottom() - 2);

    if (selected)
        painter->setPen(option.palette.highlightedText().color());
    else
        painter->setPen(option.palette.text().color());

    QFontMetrics fm(painter->font());
    QString elided = fm.elidedText(name, Qt::ElideMiddle, textRect.width());
    painter->drawText(textRect, Qt::AlignHCenter | Qt::AlignTop, elided);

    painter->restore();
}

void PoseDelegate::paintMiniIconMode(QPainter *painter, const QStyleOptionViewItem &option,
                                      const QModelIndex &index) const
{
    painter->save();

    QRect rect = option.rect;
    bool selected = option.state & QStyle::State_Selected;

    if (selected)
        painter->fillRect(rect, option.palette.highlight());

    // Small icon on the left
    QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
    QRect iconRect(rect.left() + 2, rect.top() + 2, 16, 16);
    icon.paint(painter, iconRect);

    // Name to the right
    QString name = index.data(Qt::DisplayRole).toString();
    QRect textRect(iconRect.right() + 4, rect.top(), rect.width() - 24, rect.height());

    if (selected)
        painter->setPen(option.palette.highlightedText().color());
    else
        painter->setPen(option.palette.text().color());

    QFontMetrics fm(painter->font());
    QString elided = fm.elidedText(name, Qt::ElideRight, textRect.width());
    painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, elided);

    painter->restore();
}

void PoseDelegate::paintListMode(QPainter *painter, const QStyleOptionViewItem &option,
                                  const QModelIndex &index) const
{
    painter->save();

    QRect rect = option.rect;
    bool selected = option.state & QStyle::State_Selected;

    if (selected)
        painter->fillRect(rect, option.palette.highlight());

    // Draw alternating row background
    if (!selected && index.row() % 2 == 1) {
        QColor alt = option.palette.alternateBase().color();
        painter->fillRect(rect, alt);
    }

    if (selected)
        painter->setPen(option.palette.highlightedText().color());
    else
        painter->setPen(option.palette.text().color());

    auto *model = index.model();
    if (!model) { painter->restore(); return; }
    QFontMetrics fm(painter->font());

    // Get tree depth and directory status from the model
    int depth = index.data(DirectoryModel::TreeDepthRole).toInt();
    bool isDir = index.data(DirectoryModel::IsDirRole).toBool();
    bool isExpanded = index.data(DirectoryModel::IsExpandedRole).toBool();

    int indent = depth * PoseView::kIndentPerLevel;

    // Column layout: [indent] [triangle] icon + name | size | modified | kind
    int x = rect.left() + 2 + indent;

    // Draw disclosure triangle for directories
    if (isDir) {
        int triSize = PoseView::kDisclosureTriangleSize;
        QRect triRect(x, rect.top() + (rect.height() - triSize) / 2, triSize, triSize);

        QStyleOption triOption;
        if (option.widget)
            triOption.initFrom(option.widget);
        triOption.rect = triRect;
        triOption.state = QStyle::State_Enabled;
        if (selected)
            triOption.state |= QStyle::State_Selected;

        QStyle *style = option.widget ? option.widget->style() : QApplication::style();
        if (isExpanded) {
            style->drawPrimitive(QStyle::PE_IndicatorArrowDown, &triOption, painter, option.widget);
        } else {
            style->drawPrimitive(QStyle::PE_IndicatorArrowRight, &triOption, painter, option.widget);
        }
        x += triSize + 2;
    } else {
        // No triangle for files, but reserve the same space for alignment
        x += PoseView::kDisclosureTriangleSize + 2;
    }

    // Icon
    QIcon icon = model->data(model->index(index.row(), 0, index.parent()), Qt::DecorationRole).value<QIcon>();
    QRect iconRect(x, rect.top() + 2, 16, 16);
    icon.paint(painter, iconRect);
    x = iconRect.right() + 4;

    // Calculate available width for columns (from after indent/triangle/icon to right edge)
    int contentLeft = x;
    int contentWidth = rect.right() - contentLeft;

    // Name column (40% of content width)
    int nameW = contentWidth * 4 / 10;
    QString name = model->data(model->index(index.row(), DirectoryModel::Name, index.parent())).toString();
    painter->drawText(QRect(x, rect.top(), nameW, rect.height()), Qt::AlignLeft | Qt::AlignVCenter,
                      fm.elidedText(name, Qt::ElideRight, nameW));
    x += nameW;

    // Size column (15%)
    int sizeW = contentWidth * 15 / 100;
    QString size = model->data(model->index(index.row(), DirectoryModel::Size, index.parent())).toString();
    painter->drawText(QRect(x, rect.top(), sizeW, rect.height()), Qt::AlignRight | Qt::AlignVCenter, size);
    x += sizeW + 8;

    // Modified column (25%)
    int modW = contentWidth * 25 / 100;
    QString mod = model->data(model->index(index.row(), DirectoryModel::Modified, index.parent())).toString();
    painter->drawText(QRect(x, rect.top(), modW, rect.height()), Qt::AlignLeft | Qt::AlignVCenter, mod);
    x += modW;

    // Kind column (remaining)
    QString kind = model->data(model->index(index.row(), DirectoryModel::Kind, index.parent())).toString();
    painter->drawText(QRect(x, rect.top(), rect.right() - x, rect.height()),
                      Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(kind, Qt::ElideRight, rect.right() - x));

    painter->restore();
}

QWidget *PoseDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &,
                                     const QModelIndex &) const
{
    auto *editor = new QLineEdit(parent);
    return editor;
}

void PoseDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    auto *lineEdit = qobject_cast<QLineEdit *>(editor);
    if (lineEdit)
        lineEdit->setText(index.data(Qt::DisplayRole).toString());
}

void PoseDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                 const QModelIndex &index) const
{
    auto *lineEdit = qobject_cast<QLineEdit *>(editor);
    if (lineEdit)
        model->setData(index, lineEdit->text(), Qt::EditRole);
}
