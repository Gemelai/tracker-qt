#pragma once

#include <QObject>
#include <QHash>

class TrackerWindow;

class SpatialManager : public QObject {
    Q_OBJECT
public:
    explicit SpatialManager(QObject *parent = nullptr);

    void registerWindow(TrackerWindow *window);
    void unregisterWindow(TrackerWindow *window);
    TrackerWindow *windowForPath(const QString &path) const;
    QList<TrackerWindow *> allWindows() const;

private:
    QHash<QString, TrackerWindow *> m_windows;
};
