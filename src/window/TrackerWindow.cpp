#include "TrackerWindow.h"
#include "NavigatorBar.h"
#include "view/PoseView.h"
#include "view/CountView.h"
#include "model/DirectoryModel.h"
#include "model/FileInfo.h"
#include "app/TrackerApp.h"
#include "app/TrackerSettings.h"
#include "metadata/MetadataStore.h"
#include "fileops/FileOps.h"
#include "fileops/UndoManager.h"
#include "fileops/ClipboardManager.h"
#include "dialogs/InfoWindow.h"
#include "dialogs/SelectionDialog.h"

#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QActionGroup>
#include <QDir>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QInputDialog>
#include <QCloseEvent>

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>

TrackerWindow::TrackerWindow(const QString &path, int fallbackViewMode, QWidget *parent)
    : QMainWindow(parent)
    , m_currentPath(path)
    , m_fallbackViewMode(fallbackViewMode)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setMinimumSize(400, 300);

    m_model = new DirectoryModel(this);
    m_poseView = new PoseView(this);
    m_poseView->setModel(m_model);

    setCentralWidget(m_poseView);

    createMenus();
    createToolbar();
    createStatusBar();
    connectModel();

    restoreWindowState();
    navigateTo(path);
}

TrackerWindow::~TrackerWindow()
{
    saveWindowState();
}

void TrackerWindow::navigateTo(const QString &path)
{
    QFileInfo fi(path);
    if (!fi.isDir()) return;

    if (!m_currentPath.isEmpty() && m_currentPath != path) {
        m_backHistory.append(m_currentPath);
        m_forwardHistory.clear();
    }

    m_currentPath = QDir(path).absolutePath();
    m_model->setRootPath(m_currentPath);

    if (m_navigator)
        m_navigator->setPath(m_currentPath);

    updateTitle();
    updateMenuState();
    emit pathChanged(m_currentPath);
}

void TrackerWindow::goBack()
{
    if (m_backHistory.isEmpty()) return;
    m_forwardHistory.prepend(m_currentPath);
    QString path = m_backHistory.takeLast();
    m_currentPath.clear(); // prevent double-push
    navigateTo(path);
}

void TrackerWindow::goForward()
{
    if (m_forwardHistory.isEmpty()) return;
    m_backHistory.append(m_currentPath);
    QString path = m_forwardHistory.takeFirst();
    m_currentPath.clear();
    navigateTo(path);
}

void TrackerWindow::goUp()
{
    QDir dir(m_currentPath);
    if (dir.cdUp())
        navigateTo(dir.absolutePath());
}

void TrackerWindow::goHome()
{
    navigateTo(QDir::homePath());
}

void TrackerWindow::newFolder()
{
    bool ok;
    QString name = QInputDialog::getText(this, "New Folder", "Name:", QLineEdit::Normal, "New Folder", &ok);
    if (!ok || name.isEmpty()) return;

    QDir dir(m_currentPath);
    if (!dir.mkdir(name))
        QMessageBox::warning(this, "Error", "Could not create folder: " + name);
}

void TrackerWindow::openSelection()
{
    auto indexes = m_poseView->selectionModel()->selectedIndexes();
    for (auto &idx : indexes) {
        if (idx.column() != 0) continue;
        auto fi = m_model->fileInfoAt(idx);
        if (fi.isDirectory()) {
            auto *app = TrackerApp::instance();
            if (app->settings()->singleWindowBrowse())
                navigateTo(fi.path());
            else
                app->openWindow(fi.path(), (int)m_poseView->viewMode());
        } else {
            QDesktopServices::openUrl(QUrl::fromLocalFile(fi.path()));
        }
    }
}

void TrackerWindow::openWith()
{
    // TODO: KOpenWithDialog integration
    openSelection();
}

void TrackerWindow::getInfo()
{
    auto indexes = m_poseView->selectionModel()->selectedIndexes();
    for (auto &idx : indexes) {
        if (idx.column() != 0) continue;
        auto fi = m_model->fileInfoAt(idx);
        auto *info = new InfoWindow(fi.path(), this);
        info->show();
    }
}

void TrackerWindow::editName()
{
    auto idx = m_poseView->selectionModel()->currentIndex();
    if (idx.isValid())
        m_poseView->edit(idx);
}

void TrackerWindow::cut()
{
    auto *cm = TrackerApp::instance()->clipboardManager();
    QList<QUrl> urls;
    for (auto &idx : m_poseView->selectionModel()->selectedIndexes()) {
        if (idx.column() == 0)
            urls.append(QUrl::fromLocalFile(m_model->fileInfoAt(idx).path()));
    }
    cm->cutFiles(urls);
}

void TrackerWindow::copy()
{
    auto *cm = TrackerApp::instance()->clipboardManager();
    QList<QUrl> urls;
    for (auto &idx : m_poseView->selectionModel()->selectedIndexes()) {
        if (idx.column() == 0)
            urls.append(QUrl::fromLocalFile(m_model->fileInfoAt(idx).path()));
    }
    cm->copyFiles(urls);
}

void TrackerWindow::paste()
{
    auto *cm = TrackerApp::instance()->clipboardManager();
    cm->pasteFiles(QUrl::fromLocalFile(m_currentPath));
}

void TrackerWindow::selectAll()
{
    m_poseView->selectAll();
}

void TrackerWindow::invertSelection()
{
    auto *sm = m_poseView->selectionModel();
    for (int i = 0; i < m_model->rowCount(); ++i) {
        auto idx = m_model->index(i, 0);
        sm->select(idx, sm->isSelected(idx) ? QItemSelectionModel::Deselect : QItemSelectionModel::Select);
    }
}

void TrackerWindow::selectByPattern()
{
    auto *dlg = new SelectionDialog(this);
    if (dlg->exec() == QDialog::Accepted) {
        QString pattern = dlg->pattern();
        bool invert = dlg->isInvert();
        QRegularExpression re(QRegularExpression::wildcardToRegularExpression(pattern),
                              QRegularExpression::CaseInsensitiveOption);

        auto *sm = m_poseView->selectionModel();
        sm->clearSelection();
        for (int i = 0; i < m_model->rowCount(); ++i) {
            auto fi = m_model->fileInfoAt(i);
            bool matches = re.match(fi.name()).hasMatch();
            if (invert) matches = !matches;
            if (matches)
                sm->select(m_model->index(i, 0), QItemSelectionModel::Select);
        }
    }
    dlg->deleteLater();
}

void TrackerWindow::moveToTrash()
{
    auto *ops = FileOps::instance();
    QList<QUrl> urls;
    for (auto &idx : m_poseView->selectionModel()->selectedIndexes()) {
        if (idx.column() == 0)
            urls.append(QUrl::fromLocalFile(m_model->fileInfoAt(idx).path()));
    }
    if (!urls.isEmpty())
        ops->trashFiles(urls);
}

void TrackerWindow::deleteSelection()
{
    auto ret = QMessageBox::question(this, "Delete",
        "Permanently delete selected items?",
        QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes) return;

    auto *ops = FileOps::instance();
    QList<QUrl> urls;
    for (auto &idx : m_poseView->selectionModel()->selectedIndexes()) {
        if (idx.column() == 0)
            urls.append(QUrl::fromLocalFile(m_model->fileInfoAt(idx).path()));
    }
    if (!urls.isEmpty())
        ops->deleteFiles(urls);
}

void TrackerWindow::setIconViewMode() { m_poseView->setViewMode(ViewMode::Icon); }
void TrackerWindow::setMiniIconViewMode() { m_poseView->setViewMode(ViewMode::MiniIcon); }
void TrackerWindow::setListViewMode() { m_poseView->setViewMode(ViewMode::List); }

void TrackerWindow::toggleShowHidden()
{
    m_model->setShowHidden(!m_model->showHidden());
}

void TrackerWindow::arrangeBy(int column)
{
    m_model->sort(column, Qt::AscendingOrder);
}

void TrackerWindow::increaseIconSize()
{
    int size = m_poseView->iconSizeValue();
    size = qMin(256, size + 16);
    m_poseView->setIconSize(size);
}

void TrackerWindow::decreaseIconSize()
{
    int size = m_poseView->iconSizeValue();
    size = qMax(16, size - 16);
    m_poseView->setIconSize(size);
}

void TrackerWindow::onDirectoryActivated(const QString &path)
{
    auto *app = TrackerApp::instance();
    if (app->settings()->singleWindowBrowse())
        navigateTo(path);
    else
        app->openWindow(path, (int)m_poseView->viewMode());
}

void TrackerWindow::onFileActivated(const QString &path)
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

void TrackerWindow::onSelectionChanged(int selected, int total)
{
    m_countView->updateCount(selected, total);
    updateMenuState();
}

void TrackerWindow::createMenus()
{
    // File menu
    auto *fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("New Folder", this, &TrackerWindow::newFolder, QKeySequence("Ctrl+Shift+N"));
    fileMenu->addSeparator();
    fileMenu->addAction("Open", this, &TrackerWindow::openSelection, QKeySequence("Ctrl+O"));
    fileMenu->addAction("Open With...", this, &TrackerWindow::openWith);
    fileMenu->addAction("Get Info", this, &TrackerWindow::getInfo, QKeySequence("Alt+I"));
    fileMenu->addAction("Edit Name", this, &TrackerWindow::editName, QKeySequence("F2"));
    fileMenu->addSeparator();
    fileMenu->addAction("Close", this, &QWidget::close, QKeySequence("Ctrl+W"));

    // Edit menu
    auto *editMenu = menuBar()->addMenu("&Edit");
    m_undoAction = editMenu->addAction("Undo", [this] {
        TrackerApp::instance()->undoManager()->undo();
    }, QKeySequence::Undo);
    m_redoAction = editMenu->addAction("Redo", [this] {
        TrackerApp::instance()->undoManager()->redo();
    }, QKeySequence::Redo);
    editMenu->addSeparator();
    editMenu->addAction("Cut", this, &TrackerWindow::cut, QKeySequence::Cut);
    editMenu->addAction("Copy", this, &TrackerWindow::copy, QKeySequence::Copy);
    m_pasteAction = editMenu->addAction("Paste", this, &TrackerWindow::paste, QKeySequence::Paste);
    editMenu->addSeparator();
    editMenu->addAction("Select All", this, &TrackerWindow::selectAll, QKeySequence::SelectAll);
    editMenu->addAction("Select...", this, &TrackerWindow::selectByPattern);
    editMenu->addAction("Invert Selection", this, &TrackerWindow::invertSelection);
    editMenu->addSeparator();
    editMenu->addAction("Move to Trash", this, &TrackerWindow::moveToTrash, QKeySequence::Delete);
    editMenu->addAction("Delete", this, &TrackerWindow::deleteSelection, QKeySequence("Shift+Delete"));

    // View menu
    auto *viewMenu = menuBar()->addMenu("&View");

    auto *modeGroup = new QActionGroup(this);
    auto *iconAction = viewMenu->addAction("Icon View", this, &TrackerWindow::setIconViewMode);
    iconAction->setCheckable(true);
    modeGroup->addAction(iconAction);
    auto *miniAction = viewMenu->addAction("Mini Icon View", this, &TrackerWindow::setMiniIconViewMode);
    miniAction->setCheckable(true);
    modeGroup->addAction(miniAction);
    auto *listAction = viewMenu->addAction("List View", this, &TrackerWindow::setListViewMode);
    listAction->setCheckable(true);
    listAction->setChecked(true);
    modeGroup->addAction(listAction);

    viewMenu->addSeparator();
    viewMenu->addAction("Clean Up", m_poseView, &PoseView::cleanUp);
    viewMenu->addAction("Auto Arrange", m_poseView, &PoseView::autoArrange);

    auto *arrangeMenu = viewMenu->addMenu("Arrange By");
    arrangeMenu->addAction("Name", [this] { arrangeBy(DirectoryModel::Name); });
    arrangeMenu->addAction("Size", [this] { arrangeBy(DirectoryModel::Size); });
    arrangeMenu->addAction("Modified", [this] { arrangeBy(DirectoryModel::Modified); });
    arrangeMenu->addAction("Kind", [this] { arrangeBy(DirectoryModel::Kind); });

    viewMenu->addSeparator();
    auto *hiddenAction = viewMenu->addAction("Show Hidden Files", this, &TrackerWindow::toggleShowHidden);
    hiddenAction->setCheckable(true);
    hiddenAction->setShortcut(QKeySequence("Ctrl+H"));

    viewMenu->addSeparator();
    viewMenu->addAction("Increase Icon Size", this, &TrackerWindow::increaseIconSize, QKeySequence("Ctrl++"));
    viewMenu->addAction("Decrease Icon Size", this, &TrackerWindow::decreaseIconSize, QKeySequence("Ctrl+-"));

    // Window menu
    auto *windowMenu = menuBar()->addMenu("&Window");
    connect(windowMenu, &QMenu::aboutToShow, [this, windowMenu] {
        windowMenu->clear();
        for (auto *w : TrackerApp::instance()->windows()) {
            auto *action = windowMenu->addAction(w->windowTitle(), [w] {
                w->raise();
                w->activateWindow();
            });
            if (w == this)
                action->setChecked(true);
        }
    });
}

void TrackerWindow::createToolbar()
{
    m_toolbar = addToolBar("Navigation");
    m_toolbar->setMovable(false);

    m_backAction = m_toolbar->addAction(QIcon::fromTheme("go-previous"), "Back", this, &TrackerWindow::goBack);
    m_backAction->setShortcut(QKeySequence("Alt+Left"));
    m_forwardAction = m_toolbar->addAction(QIcon::fromTheme("go-next"), "Forward", this, &TrackerWindow::goForward);
    m_forwardAction->setShortcut(QKeySequence("Alt+Right"));
    m_toolbar->addAction(QIcon::fromTheme("go-up"), "Up", this, &TrackerWindow::goUp)->setShortcut(QKeySequence("Alt+Up"));
    m_toolbar->addAction(QIcon::fromTheme("go-home"), "Home", this, &TrackerWindow::goHome);

    m_toolbar->addSeparator();

    m_navigator = new NavigatorBar(this);
    m_toolbar->addWidget(m_navigator);

    connect(m_navigator, &NavigatorBar::pathActivated, this, &TrackerWindow::navigateTo);
}

void TrackerWindow::createStatusBar()
{
    m_countView = new CountView(this);
    statusBar()->addPermanentWidget(m_countView);
}

void TrackerWindow::updateTitle()
{
    auto *settings = TrackerApp::instance()->settings();
    if (settings && settings->showFullPathInTitleBar())
        setWindowTitle(m_currentPath);
    else {
        QDir dir(m_currentPath);
        setWindowTitle(dir.dirName().isEmpty() ? "/" : dir.dirName());
    }
}

void TrackerWindow::updateMenuState()
{
    bool hasSel = m_poseView->selectionModel() && m_poseView->selectionModel()->hasSelection();
    auto *um = TrackerApp::instance()->undoManager();
    auto *cm = TrackerApp::instance()->clipboardManager();

    if (m_undoAction) m_undoAction->setEnabled(um && um->canUndo());
    if (m_redoAction) m_redoAction->setEnabled(um && um->canRedo());
    if (m_pasteAction) m_pasteAction->setEnabled(cm && cm->canPaste());
    if (m_backAction) m_backAction->setEnabled(!m_backHistory.isEmpty());
    if (m_forwardAction) m_forwardAction->setEnabled(!m_forwardHistory.isEmpty());
}

void TrackerWindow::saveWindowState()
{
    auto *store = TrackerApp::instance()->metadataStore();
    if (!store) return;

    auto state = store->loadViewState(m_currentPath);
    state.viewMode = (int)m_poseView->viewMode();
    state.iconSize = m_poseView->iconSizeValue();
    state.windowGeometry = QRectF(pos().x(), pos().y(), width(), height());
    store->saveViewState(m_currentPath, state);
}

void TrackerWindow::restoreWindowState()
{
    auto *store = TrackerApp::instance()->metadataStore();
    if (!store) return;

    auto state = store->loadViewState(m_currentPath);
    if (state.hasWindowGeometry()) {
        move((int)state.windowGeometry.x(), (int)state.windowGeometry.y());
        resize((int)state.windowGeometry.width(), (int)state.windowGeometry.height());
    }
    if (state.fromDatabase) {
        m_poseView->setViewMode((ViewMode)state.viewMode);
    } else if (m_fallbackViewMode >= 0) {
        m_poseView->setViewMode((ViewMode)m_fallbackViewMode);
    } else {
        auto *settings = TrackerApp::instance()->settings();
        m_poseView->setViewMode((ViewMode)settings->defaultViewMode());
    }
    m_poseView->setIconSize(state.iconSize);
}

void TrackerWindow::connectModel()
{
    connect(m_poseView, &PoseView::directoryActivated, this, &TrackerWindow::onDirectoryActivated);
    connect(m_poseView, &PoseView::fileActivated, this, &TrackerWindow::onFileActivated);
    connect(m_poseView, &PoseView::selectionCountChanged, this, &TrackerWindow::onSelectionChanged);
    connect(m_poseView, &PoseView::contextMenuRequested, this, &TrackerWindow::onContextMenu);
}

void TrackerWindow::onContextMenu(const QPoint &globalPos, const QModelIndex &index)
{
    QMenu menu(this);

    if (index.isValid()) {
        auto fi = m_model->fileInfoAt(index);

        if (fi.isDirectory()) {
            menu.addAction(QIcon::fromTheme("folder-open"), "Open", [this, fi] {
                onDirectoryActivated(fi.path());
            });
            int parentMode = (int)m_poseView->viewMode();
            menu.addAction("Open in New Window", [fi, parentMode] {
                TrackerApp::instance()->openWindow(fi.path(), parentMode);
            });
        } else {
            menu.addAction(QIcon::fromTheme("document-open"), "Open", [this, fi] {
                onFileActivated(fi.path());
            });

            // Open With submenu — populated from KDE service list for this MIME type
            QString mime = m_model->data(index, DirectoryModel::MimeTypeRole).toString();
            KService::List services = KApplicationTrader::queryByMimeType(mime);
            if (!services.isEmpty()) {
                auto *openWithMenu = menu.addMenu(QIcon::fromTheme("document-open"), "Open With");
                for (const auto &svc : services) {
                    openWithMenu->addAction(QIcon::fromTheme(svc->icon()), svc->name(),
                        [svc, fi] {
                            auto *job = new KIO::ApplicationLauncherJob(svc);
                            job->setUrls({QUrl::fromLocalFile(fi.path())});
                            job->start();
                        });
                }
            }
        }
        menu.addSeparator();

        menu.addAction(QIcon::fromTheme("edit-cut"), "Cut", this, &TrackerWindow::cut, QKeySequence::Cut);
        menu.addAction(QIcon::fromTheme("edit-copy"), "Copy", this, &TrackerWindow::copy, QKeySequence::Copy);
        menu.addSeparator();

        menu.addAction(QIcon::fromTheme("edit-rename"), "Rename", this, &TrackerWindow::editName, QKeySequence("F2"));
        menu.addAction(QIcon::fromTheme("user-trash"), "Move to Trash", this, &TrackerWindow::moveToTrash, QKeySequence::Delete);
        menu.addSeparator();

        menu.addAction(QIcon::fromTheme("document-properties"), "Get Info", this, &TrackerWindow::getInfo, QKeySequence("Alt+I"));
    } else {
        // Right-click on empty space
        menu.addAction(QIcon::fromTheme("folder-new"), "New Folder", this, &TrackerWindow::newFolder);

        auto *cm = TrackerApp::instance()->clipboardManager();
        auto *pasteAction = menu.addAction(QIcon::fromTheme("edit-paste"), "Paste", this, &TrackerWindow::paste);
        pasteAction->setEnabled(cm && cm->canPaste());
        menu.addSeparator();

        menu.addAction("Select All", this, &TrackerWindow::selectAll, QKeySequence::SelectAll);
        menu.addSeparator();

        auto *viewMenu = menu.addMenu("View");
        viewMenu->addAction("Icon View", this, &TrackerWindow::setIconViewMode, QKeySequence("Ctrl+1"));
        viewMenu->addAction("Mini Icon View", this, &TrackerWindow::setMiniIconViewMode, QKeySequence("Ctrl+2"));
        viewMenu->addAction("List View", this, &TrackerWindow::setListViewMode, QKeySequence("Ctrl+3"));
        viewMenu->addSeparator();
        viewMenu->addAction("Clean Up", m_poseView, &PoseView::cleanUp);

        auto *arrangeMenu = menu.addMenu("Arrange By");
        arrangeMenu->addAction("Name", [this] { arrangeBy(DirectoryModel::Name); });
        arrangeMenu->addAction("Size", [this] { arrangeBy(DirectoryModel::Size); });
        arrangeMenu->addAction("Modified", [this] { arrangeBy(DirectoryModel::Modified); });
        arrangeMenu->addAction("Kind", [this] { arrangeBy(DirectoryModel::Kind); });
    }

    menu.exec(globalPos);
}

void TrackerWindow::closeEvent(QCloseEvent *event)
{
    saveWindowState();
    QMainWindow::closeEvent(event);
}

void TrackerWindow::moveEvent(QMoveEvent *event)
{
    QMainWindow::moveEvent(event);
}

void TrackerWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
}
