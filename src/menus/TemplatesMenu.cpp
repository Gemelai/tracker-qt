#include "TemplatesMenu.h"
#include <QStandardPaths>
#include <QDirIterator>
#include <QIcon>
#include <QMimeDatabase>

TemplatesMenu::TemplatesMenu(QWidget *parent)
    : QMenu("New From Template", parent)
{
    connect(this, &QMenu::aboutToShow, this, &TemplatesMenu::populate);
}

void TemplatesMenu::populate()
{
    clear();

    QStringList templateDirs = {
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/templates",
        "/usr/share/templates",
    };

    QMimeDatabase mimeDb;

    for (auto &dir : templateDirs) {
        QDirIterator it(dir, QDir::Files | QDir::NoDotAndDotDot);
        while (it.hasNext()) {
            it.next();
            QString path = it.filePath();
            QString name = it.fileName();
            auto mime = mimeDb.mimeTypeForFile(path);

            auto *action = addAction(
                QIcon::fromTheme(mime.iconName(), QIcon::fromTheme("text-x-generic")),
                name);
            connect(action, &QAction::triggered, [this, path] {
                emit templateSelected(path);
            });
        }
    }

    if (isEmpty())
        addAction("(no templates)")->setEnabled(false);
}
