set(TRACKER_SOURCES
    main.cpp
    app/TrackerApp.cpp
    app/TrackerSettings.cpp
    metadata/MetadataStore.cpp
    metadata/ViewStateData.cpp
    metadata/ColumnDef.cpp
    model/FileInfo.cpp
    model/DirectoryModel.cpp
    model/IconProvider.cpp
    model/MimeHelper.cpp
    view/PoseView.cpp
    view/PoseDelegate.cpp
    view/TitleView.cpp
    view/CountView.cpp
    view/TextWidget.cpp
    window/TrackerWindow.cpp
    window/NavigatorBar.cpp
    window/DraggableIcon.cpp
    fileops/FileOps.cpp
    fileops/UndoManager.cpp
    fileops/ClipboardManager.cpp
    query/QueryPredicate.cpp
    query/LiveQuery.cpp
    query/QueryWindow.cpp
    query/QueryModel.cpp
    dialogs/InfoWindow.cpp
    dialogs/PermissionsView.cpp
    dialogs/SelectionDialog.cpp
    dialogs/PreferencesDialog.cpp
    menus/NavMenu.cpp
    menus/FavoritesMenu.cpp
    menus/TemplatesMenu.cpp
    menus/MountMenu.cpp
    core/Shortcuts.cpp
    core/TrashManager.cpp
    core/SpatialManager.cpp
    core/Utilities.cpp
    preview/MarkdownPreviewWidget.cpp
)

set(TRACKER_HEADERS
    app/TrackerApp.h
    app/TrackerSettings.h
    metadata/MetadataStore.h
    metadata/MetadataSchema.h
    metadata/ViewStateData.h
    metadata/ColumnDef.h
    model/FileInfo.h
    model/DirectoryModel.h
    model/IconProvider.h
    model/MimeHelper.h
    view/PoseView.h
    view/PoseDelegate.h
    view/TitleView.h
    view/CountView.h
    view/TextWidget.h
    view/ViewModes.h
    window/TrackerWindow.h
    window/NavigatorBar.h
    window/DraggableIcon.h
    fileops/FileOps.h
    fileops/UndoManager.h
    fileops/ClipboardManager.h
    query/QueryPredicate.h
    query/LiveQuery.h
    query/QueryWindow.h
    query/QueryModel.h
    dialogs/InfoWindow.h
    dialogs/PermissionsView.h
    dialogs/SelectionDialog.h
    dialogs/PreferencesDialog.h
    menus/NavMenu.h
    menus/FavoritesMenu.h
    menus/TemplatesMenu.h
    menus/MountMenu.h
    core/Shortcuts.h
    core/TrashManager.h
    core/SpatialManager.h
    core/Utilities.h
    preview/MarkdownPreviewWidget.h
)

# BPF monitor sources
if(HAVE_BPF)
    list(APPEND TRACKER_SOURCES bpf/FsMonitor.cpp)
    list(APPEND TRACKER_HEADERS bpf/FsMonitor.h bpf/fsmonitor.h)
else()
    list(APPEND TRACKER_SOURCES bpf/FsMonitor.cpp)
    list(APPEND TRACKER_HEADERS bpf/FsMonitor.h bpf/fsmonitor.h)
endif()

add_executable(tracker-qt ${TRACKER_SOURCES} ${TRACKER_HEADERS})

target_include_directories(tracker-qt PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${SQLite3_INCLUDE_DIRS}
)

target_link_libraries(tracker-qt PRIVATE
    Qt6::Widgets
    Qt6::DBus
    SQLite::SQLite3
    KF6::KIOCore
    KF6::KIOWidgets
    KF6::KIOFileWidgets
    KF6::Bookmarks
    KF6::Completion
    KF6::ConfigWidgets
    KF6::CoreAddons
    KF6::I18n
    KF6::IconThemes
    KF6::WidgetsAddons
    KF6::JobWidgets
    KF6::Solid
)

target_link_libraries(tracker-qt PRIVATE mdread)

if(KF6Baloo_FOUND)
    target_link_libraries(tracker-qt PRIVATE KF6::Baloo)
endif()

if(LIBBPF_FOUND)
    target_include_directories(tracker-qt PRIVATE ${LIBBPF_INCLUDE_DIRS})
    target_link_libraries(tracker-qt PRIVATE ${LIBBPF_LIBRARIES} ${LIBELF_LIBRARIES})
endif()

install(TARGETS tracker-qt DESTINATION bin)
