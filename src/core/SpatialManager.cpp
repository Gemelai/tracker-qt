#include "SpatialManager.h"
#include "window/TrackerWindow.h"
#include <QDir>

SpatialManager::SpatialManager(QObject *parent) : QObject(parent) {}

void SpatialManager::registerWindow(TrackerWindow *window)
{
    m_windows[QDir(window->currentPath()).absolutePath()] = window;
}

void SpatialManager::unregisterWindow(TrackerWindow *window)
{
    auto it = m_windows.begin();
    while (it != m_windows.end()) {
        if (it.value() == window)
            it = m_windows.erase(it);
        else
            ++it;
    }
}

TrackerWindow *SpatialManager::windowForPath(const QString &path) const
{
    return m_windows.value(QDir(path).absolutePath(), nullptr);
}

QList<TrackerWindow *> SpatialManager::allWindows() const
{
    return m_windows.values();
}
