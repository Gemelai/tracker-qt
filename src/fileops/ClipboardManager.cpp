#include "ClipboardManager.h"
#include "FileOps.h"
#include <QApplication>
#include <QClipboard>
#include <QMimeData>

ClipboardManager::ClipboardManager(QObject *parent)
    : QObject(parent)
{
    connect(QApplication::clipboard(), &QClipboard::dataChanged,
            this, &ClipboardManager::onClipboardChanged);
}

void ClipboardManager::cutFiles(const QList<QUrl> &urls)
{
    auto *mimeData = new QMimeData;
    mimeData->setUrls(urls);
    mimeData->setData("application/x-kde-cutselection", "1");
    QApplication::clipboard()->setMimeData(mimeData);
    m_isCut = true;
}

void ClipboardManager::copyFiles(const QList<QUrl> &urls)
{
    auto *mimeData = new QMimeData;
    mimeData->setUrls(urls);
    QApplication::clipboard()->setMimeData(mimeData);
    m_isCut = false;
}

bool ClipboardManager::canPaste() const
{
    auto *md = QApplication::clipboard()->mimeData();
    return md && md->hasUrls();
}

bool ClipboardManager::isCutOperation() const
{
    auto *md = QApplication::clipboard()->mimeData();
    return md && md->data("application/x-kde-cutselection") == "1";
}

QList<QUrl> ClipboardManager::clipboardUrls() const
{
    auto *md = QApplication::clipboard()->mimeData();
    return md ? md->urls() : QList<QUrl>();
}

void ClipboardManager::pasteFiles(const QUrl &destDir)
{
    auto urls = clipboardUrls();
    if (urls.isEmpty()) return;

    auto *ops = FileOps::instance();
    if (isCutOperation()) {
        ops->moveFiles(urls, destDir);
        QApplication::clipboard()->clear();
    } else {
        ops->copyFiles(urls, destDir);
    }
}

void ClipboardManager::onClipboardChanged()
{
    emit clipboardChanged();
}
