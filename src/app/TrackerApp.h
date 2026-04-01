#pragma once

#include <QApplication>
#include <QList>
#include <QPointer>

class TrackerWindow;
class MetadataStore;
class FsMonitor;
class SpatialManager;
class TrashManager;
class TrackerSettings;
class UndoManager;
class ClipboardManager;

class TrackerApp : public QApplication {
    Q_OBJECT
public:
    TrackerApp(int &argc, char **argv);
    ~TrackerApp() override;

    static TrackerApp *instance();

    // fallbackViewMode: used when the directory has no saved state (inherits from parent window)
    TrackerWindow *openWindow(const QString &path, int fallbackViewMode = -1);
    void closeWindow(TrackerWindow *window);
    QList<TrackerWindow *> windows() const;

    MetadataStore *metadataStore() const { return m_metadataStore; }
    FsMonitor *fsMonitor() const { return m_fsMonitor; }
    SpatialManager *spatialManager() const { return m_spatialManager; }
    TrashManager *trashManager() const { return m_trashManager; }
    TrackerSettings *settings() const { return m_settings; }
    UndoManager *undoManager() const { return m_undoManager; }
    ClipboardManager *clipboardManager() const { return m_clipboardManager; }

signals:
    void windowOpened(TrackerWindow *window);
    void windowClosed(TrackerWindow *window);

private:
    MetadataStore *m_metadataStore = nullptr;
    FsMonitor *m_fsMonitor = nullptr;
    SpatialManager *m_spatialManager = nullptr;
    TrashManager *m_trashManager = nullptr;
    TrackerSettings *m_settings = nullptr;
    UndoManager *m_undoManager = nullptr;
    ClipboardManager *m_clipboardManager = nullptr;
    QList<QPointer<TrackerWindow>> m_windows;
};
