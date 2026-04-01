#include "DraggableIcon.h"
#include <QDrag>
#include <QMimeData>
#include <QMouseEvent>
#include <QApplication>
#include <QUrl>
#include <QIcon>

DraggableIcon::DraggableIcon(const QString &path, QWidget *parent)
    : QLabel(parent), m_path(path)
{
    setPixmap(QIcon::fromTheme("folder").pixmap(22, 22));
    setFixedSize(24, 24);
}

void DraggableIcon::setPath(const QString &path)
{
    m_path = path;
}

void DraggableIcon::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_dragStart = event->pos();
    QLabel::mousePressEvent(event);
}

void DraggableIcon::mouseMoveEvent(QMouseEvent *event)
{
    if (!(event->buttons() & Qt::LeftButton)) return;
    if ((event->pos() - m_dragStart).manhattanLength() < QApplication::startDragDistance()) return;

    auto *drag = new QDrag(this);
    auto *mimeData = new QMimeData;
    mimeData->setUrls({QUrl::fromLocalFile(m_path)});
    drag->setMimeData(mimeData);
    drag->setPixmap(QIcon::fromTheme("folder").pixmap(32, 32));
    drag->exec(Qt::CopyAction | Qt::MoveAction);
}
