#pragma once

#include <QObject>

class TrackerWindow;

class Shortcuts : public QObject {
    Q_OBJECT
public:
    static void install(TrackerWindow *window);
};
