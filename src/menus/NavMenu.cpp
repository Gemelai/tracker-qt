#include "NavMenu.h"
#include <QDir>
#include <QDirIterator>
#include <QIcon>

NavMenu::NavMenu(const QString &dirPath, QWidget *parent)
    : QMenu(QDir(dirPath).dirName(), parent)
{
    connect(this, &QMenu::aboutToShow, this, &NavMenu::populate);
    setProperty("dirPath", dirPath);
}

void NavMenu::populate()
{
    clear();
    QString path = property("dirPath").toString();
    QDir dir(path);

    QDirIterator it(path, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
    while (it.hasNext()) {
        it.next();
        QString subPath = it.filePath();
        QString name = it.fileName();

        auto *sub = new NavMenu(subPath, this);
        sub->setIcon(QIcon::fromTheme("folder"));
        connect(sub, &NavMenu::directorySelected, this, &NavMenu::directorySelected);

        // Also allow clicking the menu item itself
        auto *action = addMenu(sub);
        connect(action, &QAction::triggered, [this, subPath] {
            emit directorySelected(subPath);
        });
    }

    if (isEmpty())
        addAction("(empty)")->setEnabled(false);
}
