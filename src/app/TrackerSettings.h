#pragma once

#include <QObject>
#include <QSettings>

class TrackerSettings : public QObject {
    Q_OBJECT
public:
    explicit TrackerSettings(QObject *parent = nullptr);

    // Display
    bool showFullPathInTitleBar() const;
    void setShowFullPathInTitleBar(bool v);

    bool sortFolderNamesFirst() const;
    void setSortFolderNamesFirst(bool v);

    bool hideDotFiles() const;
    void setHideDotFiles(bool v);

    bool typeAheadFiltering() const;
    void setTypeAheadFiltering(bool v);

    bool generateThumbnails() const;
    void setGenerateThumbnails(bool v);

    // Windows
    bool singleWindowBrowse() const;
    void setSingleWindowBrowse(bool v);

    bool showNavigator() const;
    void setShowNavigator(bool v);

    bool showStatusBar() const;
    void setShowStatusBar(bool v);

    // Default view
    int defaultViewMode() const;
    void setDefaultViewMode(int mode);

    int defaultIconSize() const;
    void setDefaultIconSize(int size);

signals:
    void settingsChanged();

private:
    QSettings m_settings;
};
