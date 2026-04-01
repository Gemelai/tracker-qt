#pragma once

#include <QMenu>
#include <QStringList>

class FavoritesMenu : public QMenu {
    Q_OBJECT
public:
    explicit FavoritesMenu(QWidget *parent = nullptr);

    void addFavorite(const QString &path);
    void removeFavorite(const QString &path);

signals:
    void favoriteSelected(const QString &path);

private:
    void rebuild();
    QStringList loadFavorites() const;
    void saveFavorites(const QStringList &favs);
};
