#pragma once

#include <QWidget>
#include <QImage>
#include <cstdint>

class MarkdownPreviewWidget : public QWidget {
    Q_OBJECT
public:
    static constexpr int kWidth  = 314;
    static constexpr int kHeight = 187;

    explicit MarkdownPreviewWidget(QWidget *parent = nullptr);

    void showAt(QPoint globalPos);
    void hidePreview();
    void setPixels(const uint8_t *pixels);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    uint8_t m_pixels[kWidth * kHeight];
    QImage  m_image;
};
