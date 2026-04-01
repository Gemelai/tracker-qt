#include "FavoritesMenu.h"
#include <QSettings>
#include <QDir>
#include <QIcon>

FavoritesMenu::FavoritesMenu(QWidget *parent)
    : QMenu("Favorites", parent)
{
    connect(this, &QMenu::aboutToShow, this, &FavoritesMenu::rebuild);
}

void FavoritesMenu::addFavorite(const QString &path)
{
    auto favs = loadFavorites();
    if (!favs.contains(path)) {
        favs.append(path);
        saveFavorites(favs);
    }
}

void FavoritesMenu::removeFavorite(const QString &path)
{
    auto favs = loadFavorites();
    favs.removeAll(path);
    saveFavorites(favs);
}

void FavoritesMenu::rebuild()
{
    clear();
    auto favs = loadFavorites();
    for (auto &path : favs) {
        QDir dir(path);
        auto *action = addAction(QIcon::fromTheme("folder"), dir.dirName());
        connect(action, &QAction::triggered, [this, path] {
            emit favoriteSelected(path);
        });
    }

    if (favs.isEmpty())
        addAction("(no favorites)")->setEnabled(false);
}

QStringList FavoritesMenu::loadFavorites() const
{
    QSettings settings("tracker-qt", "tracker-qt");
    return settings.value("favorites/paths").toStringList();
}

void FavoritesMenu::saveFavorites(const QStringList &favs)
{
    QSettings settings("tracker-qt", "tracker-qt");
    settings.setValue("favorites/paths", favs);
}
