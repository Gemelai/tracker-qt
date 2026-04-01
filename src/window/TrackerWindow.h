#pragma once

#include <QMainWindow>
#include <QStringList>
#include "view/ViewModes.h"

class PoseView;
class CountView;
class NavigatorBar;
class DraggableIcon;
class DirectoryModel;
class QToolBar;

class TrackerWindow : public QMainWindow {
    Q_OBJECT
public:
    // fallbackViewMode: used when the directory has no saved state (-1 = use global default)
    explicit TrackerWindow(const QString &path, int fallbackViewMode = -1, QWidget *parent = nullptr);
    ~TrackerWindow() override;

    void navigateTo(const QString &path);
    PoseView *poseView() const { return m_poseView; }
    DirectoryModel *model() const { return m_model; }
    QString currentPath() const { return m_currentPath; }

public slots:
    void goBack();
    void goForward();
    void goUp();
    void goHome();

    // File menu
    void newFolder();
    void openSelection();
    void openWith();
    void getInfo();
    void editName();

    // Edit menu
    void cut();
    void copy();
    void paste();
    void selectAll();
    void invertSelection();
    void selectByPattern();
    void moveToTrash();
    void deleteSelection();

    // View menu
    void setIconViewMode();
    void setMiniIconViewMode();
    void setListViewMode();
    void toggleShowHidden();
    void arrangeBy(int column);
    void increaseIconSize();
    void decreaseIconSize();

signals:
    void pathChanged(const QString &path);

protected:
    void closeEvent(QCloseEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onDirectoryActivated(const QString &path);
    void onFileActivated(const QString &path);
    void onSelectionChanged(int selected, int total);
    void onContextMenu(const QPoint &globalPos, const QModelIndex &index);

private:
    void createMenus();
    void createToolbar();
    void createStatusBar();
    void updateTitle();
    void updateMenuState();
    void saveWindowState();
    void restoreWindowState();
    void connectModel();

    PoseView *m_poseView = nullptr;
    DirectoryModel *m_model = nullptr;
    NavigatorBar *m_navigator = nullptr;
    CountView *m_countView = nullptr;
    QToolBar *m_toolbar = nullptr;

    QString m_currentPath;
    int m_fallbackViewMode = -1;  // inherited from parent; -1 means use global default
    QStringList m_backHistory;
    QStringList m_forwardHistory;

    // Menu actions for enabling/disabling
    QAction *m_undoAction = nullptr;
    QAction *m_redoAction = nullptr;
    QAction *m_pasteAction = nullptr;
    QAction *m_backAction = nullptr;
    QAction *m_forwardAction = nullptr;
};
