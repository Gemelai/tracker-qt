#include "MountMenu.h"
#include <QStorageInfo>
#include <QIcon>

MountMenu::MountMenu(QWidget *parent)
    : QMenu("Volumes", parent)
{
    connect(this, &QMenu::aboutToShow, this, &MountMenu::populate);
}

void MountMenu::populate()
{
    clear();

    for (auto &vol : QStorageInfo::mountedVolumes()) {
        if (!vol.isReady()) continue;

        QString label = vol.displayName();
        if (label.isEmpty())
            label = vol.rootPath();

        QString info = QString(" (%1 free)")
            .arg(QLocale().formattedDataSize(vol.bytesAvailable()));

        auto *action = addAction(QIcon::fromTheme("drive-harddisk"), label + info);
        QString mountPoint = vol.rootPath();
        connect(action, &QAction::triggered, [this, mountPoint] {
            emit volumeSelected(mountPoint);
        });
    }
}
