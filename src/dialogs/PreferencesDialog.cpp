#include "PreferencesDialog.h"
#include "app/TrackerApp.h"
#include "app/TrackerSettings.h"

#include <QVBoxLayout>
#include <QTabWidget>
#include <QCheckBox>
#include <QGroupBox>
#include <QFormLayout>
#include <QPushButton>
#include <QDialogButtonBox>

PreferencesDialog::PreferencesDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Preferences");
    setMinimumSize(400, 300);

    auto *settings = TrackerApp::instance()->settings();
    auto *layout = new QVBoxLayout(this);
    auto *tabs = new QTabWidget;

    // Display tab
    auto *displayTab = new QWidget;
    auto *displayLayout = new QVBoxLayout(displayTab);
    auto *showFullPath = new QCheckBox("Show full path in title bar");
    showFullPath->setChecked(settings->showFullPathInTitleBar());
    connect(showFullPath, &QCheckBox::toggled, settings, &TrackerSettings::setShowFullPathInTitleBar);
    displayLayout->addWidget(showFullPath);

    auto *sortFolders = new QCheckBox("Sort folder names first");
    sortFolders->setChecked(settings->sortFolderNamesFirst());
    connect(sortFolders, &QCheckBox::toggled, settings, &TrackerSettings::setSortFolderNamesFirst);
    displayLayout->addWidget(sortFolders);

    auto *hideDot = new QCheckBox("Hide dot files");
    hideDot->setChecked(settings->hideDotFiles());
    connect(hideDot, &QCheckBox::toggled, settings, &TrackerSettings::setHideDotFiles);
    displayLayout->addWidget(hideDot);

    auto *typeAhead = new QCheckBox("Type-ahead filtering");
    typeAhead->setChecked(settings->typeAheadFiltering());
    connect(typeAhead, &QCheckBox::toggled, settings, &TrackerSettings::setTypeAheadFiltering);
    displayLayout->addWidget(typeAhead);

    auto *thumbs = new QCheckBox("Generate image thumbnails");
    thumbs->setChecked(settings->generateThumbnails());
    connect(thumbs, &QCheckBox::toggled, settings, &TrackerSettings::setGenerateThumbnails);
    displayLayout->addWidget(thumbs);

    displayLayout->addStretch();
    tabs->addTab(displayTab, "Display");

    // Windows tab
    auto *windowTab = new QWidget;
    auto *windowLayout = new QVBoxLayout(windowTab);
    auto *singleWindow = new QCheckBox("Single window browse mode");
    singleWindow->setChecked(settings->singleWindowBrowse());
    connect(singleWindow, &QCheckBox::toggled, settings, &TrackerSettings::setSingleWindowBrowse);
    windowLayout->addWidget(singleWindow);

    auto *showNav = new QCheckBox("Show navigator");
    showNav->setChecked(settings->showNavigator());
    connect(showNav, &QCheckBox::toggled, settings, &TrackerSettings::setShowNavigator);
    windowLayout->addWidget(showNav);

    auto *showStatus = new QCheckBox("Show status bar");
    showStatus->setChecked(settings->showStatusBar());
    connect(showStatus, &QCheckBox::toggled, settings, &TrackerSettings::setShowStatusBar);
    windowLayout->addWidget(showStatus);

    windowLayout->addStretch();
    tabs->addTab(windowTab, "Windows");

    layout->addWidget(tabs);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    layout->addWidget(buttons);
}
