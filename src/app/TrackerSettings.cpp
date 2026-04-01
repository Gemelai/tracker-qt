#include "TrackerSettings.h"

TrackerSettings::TrackerSettings(QObject *parent)
    : QObject(parent)
    , m_settings("tracker-qt", "tracker-qt")
{
}

bool TrackerSettings::showFullPathInTitleBar() const { return m_settings.value("display/showFullPath", false).toBool(); }
void TrackerSettings::setShowFullPathInTitleBar(bool v) { m_settings.setValue("display/showFullPath", v); emit settingsChanged(); }

bool TrackerSettings::sortFolderNamesFirst() const { return m_settings.value("display/sortFoldersFirst", true).toBool(); }
void TrackerSettings::setSortFolderNamesFirst(bool v) { m_settings.setValue("display/sortFoldersFirst", v); emit settingsChanged(); }

bool TrackerSettings::hideDotFiles() const { return m_settings.value("display/hideDotFiles", true).toBool(); }
void TrackerSettings::setHideDotFiles(bool v) { m_settings.setValue("display/hideDotFiles", v); emit settingsChanged(); }

bool TrackerSettings::typeAheadFiltering() const { return m_settings.value("display/typeAheadFiltering", true).toBool(); }
void TrackerSettings::setTypeAheadFiltering(bool v) { m_settings.setValue("display/typeAheadFiltering", v); emit settingsChanged(); }

bool TrackerSettings::generateThumbnails() const { return m_settings.value("display/generateThumbnails", true).toBool(); }
void TrackerSettings::setGenerateThumbnails(bool v) { m_settings.setValue("display/generateThumbnails", v); emit settingsChanged(); }

bool TrackerSettings::singleWindowBrowse() const { return m_settings.value("windows/singleWindow", false).toBool(); }
void TrackerSettings::setSingleWindowBrowse(bool v) { m_settings.setValue("windows/singleWindow", v); emit settingsChanged(); }

bool TrackerSettings::showNavigator() const { return m_settings.value("windows/showNavigator", true).toBool(); }
void TrackerSettings::setShowNavigator(bool v) { m_settings.setValue("windows/showNavigator", v); emit settingsChanged(); }

bool TrackerSettings::showStatusBar() const { return m_settings.value("windows/showStatusBar", true).toBool(); }
void TrackerSettings::setShowStatusBar(bool v) { m_settings.setValue("windows/showStatusBar", v); emit settingsChanged(); }

int TrackerSettings::defaultViewMode() const { return m_settings.value("view/defaultMode", 2).toInt(); }
void TrackerSettings::setDefaultViewMode(int mode) { m_settings.setValue("view/defaultMode", mode); emit settingsChanged(); }

int TrackerSettings::defaultIconSize() const { return m_settings.value("view/defaultIconSize", 48).toInt(); }
void TrackerSettings::setDefaultIconSize(int size) { m_settings.setValue("view/defaultIconSize", size); emit settingsChanged(); }
