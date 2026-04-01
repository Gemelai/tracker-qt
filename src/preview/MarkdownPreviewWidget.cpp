#include "MarkdownPreviewWidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QScreen>
#include <QGuiApplication>
#include <cstring>

MarkdownPreviewWidget::MarkdownPreviewWidget(QWidget *parent)
    : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint)
    , m_image(m_pixels, kWidth, kHeight, kWidth, QImage::Format_Grayscale8)
{
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFixedSize(kWidth, kHeight);
    memset(m_pixels, 0xFF, sizeof(m_pixels)); // white init
}

void MarkdownPreviewWidget::showAt(QPoint globalPos)
{
    QPoint pos(globalPos.x() + 16, globalPos.y());

    QScreen *screen = QGuiApplication::screenAt(globalPos);
    if (screen) {
        QRect avail = screen->availableGeometry();
        int bottom = pos.y() + kHeight;
        if (bottom > avail.bottom())
            pos.setY(avail.bottom() - kHeight);
        if (pos.y() < avail.top())
            pos.setY(avail.top());
        if (pos.x() + kWidth > avail.right())
            pos.setX(globalPos.x() - kWidth - 8);
    }

    move(pos);
    show();
}

void MarkdownPreviewWidget::hidePreview()
{
    hide();
}

void MarkdownPreviewWidget::setPixels(const uint8_t *pixels)
{
    memcpy(m_pixels, pixels, sizeof(m_pixels));
    m_image = QImage(m_pixels, kWidth, kHeight, kWidth, QImage::Format_Grayscale8);
    update();
}

void MarkdownPreviewWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.drawImage(0, 0, m_image);
}
