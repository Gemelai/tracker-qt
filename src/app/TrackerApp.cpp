#include "TrackerApp.h"
#include "TrackerSettings.h"
#include "metadata/MetadataStore.h"
#include "bpf/FsMonitor.h"
#include "core/SpatialManager.h"
#include "core/TrashManager.h"
#include "fileops/UndoManager.h"
#include "fileops/ClipboardManager.h"
#include "window/TrackerWindow.h"
#include <QIcon>

TrackerApp::TrackerApp(int &argc, char **argv)
    : QApplication(argc, argv)
{
    setApplicationName("tracker-qt");
    setApplicationDisplayName("Tracker");
    setApplicationVersion("0.1.0");
    setOrganizationName("tracker-qt");
    setWindowIcon(QIcon::fromTheme("tracker-qt", QIcon::fromTheme("system-file-manager")));

    // Optional: set a custom icon theme for the full retro experience
    // QIcon::setThemeName("BeOS-r5-Icons");
    // QIcon::setThemeSearchPaths(QIcon::themeSearchPaths() << "/path/to/theme/parent/dir");

    m_settings = new TrackerSettings(this);
    m_metadataStore = new MetadataStore(this);
    m_fsMonitor = new FsMonitor(this);
    m_spatialManager = new SpatialManager(this);
    m_trashManager = new TrashManager(this);
    m_undoManager = new UndoManager(this);
    m_clipboardManager = new ClipboardManager(this);

    m_fsMonitor->init();
    m_trashManager->init();
}

TrackerApp::~TrackerApp() = default;

TrackerApp *TrackerApp::instance()
{
    return qobject_cast<TrackerApp *>(QCoreApplication::instance());
}

TrackerWindow *TrackerApp::openWindow(const QString &path, int fallbackViewMode)
{
    // Spatial mode: reuse existing window for this directory
    if (auto *existing = m_spatialManager->windowForPath(path)) {
        existing->raise();
        existing->activateWindow();
        return existing;
    }

    auto *window = new TrackerWindow(path, fallbackViewMode);
    m_windows.append(window);
    m_spatialManager->registerWindow(window);

    connect(window, &QObject::destroyed, this, [this, window] {
        m_windows.removeAll(nullptr);
        m_spatialManager->unregisterWindow(window);
        emit windowClosed(window);
    });

    window->show();
    emit windowOpened(window);
    return window;
}

void TrackerApp::closeWindow(TrackerWindow *window)
{
    if (window)
        window->close();
}

QList<TrackerWindow *> TrackerApp::windows() const
{
    QList<TrackerWindow *> result;
    for (auto &wp : m_windows) {
        if (wp)
            result.append(wp);
    }
    return result;
}
