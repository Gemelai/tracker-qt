#pragma once

#include <QObject>
#include <QUrl>
#include <QList>

class ClipboardManager : public QObject {
    Q_OBJECT
public:
    explicit ClipboardManager(QObject *parent = nullptr);

    void cutFiles(const QList<QUrl> &urls);
    void copyFiles(const QList<QUrl> &urls);
    bool canPaste() const;
    bool isCutOperation() const;
    QList<QUrl> clipboardUrls() const;
    void pasteFiles(const QUrl &destDir);

signals:
    void clipboardChanged();

private slots:
    void onClipboardChanged();

private:
    bool m_isCut = false;
};
