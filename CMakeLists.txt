cmake_minimum_required(VERSION 3.20)
project(tracker-qt VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Core dependencies
find_package(Qt6 REQUIRED COMPONENTS Widgets DBus)
find_package(SQLite3 REQUIRED)

# KDE Frameworks 6
find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH} ${CMAKE_SOURCE_DIR}/cmake)

find_package(KF6 REQUIRED COMPONENTS
    KIO
    Bookmarks
    Completion
    ConfigWidgets
    CoreAddons
    I18n
    IconThemes
    WidgetsAddons
    JobWidgets
    Solid
)

# Optional: Baloo for file indexing integration
find_package(KF6Baloo QUIET)
if(KF6Baloo_FOUND)
    add_definitions(-DHAVE_BALOO)
endif()

# Optional: libbpf for BPF filesystem monitoring
find_package(PkgConfig)
pkg_check_modules(LIBBPF QUIET libbpf)
pkg_check_modules(LIBELF QUIET libelf)
if(LIBBPF_FOUND AND LIBELF_FOUND)
    add_definitions(-DHAVE_BPF)
    find_program(CLANG_EXE clang)
    find_program(BPFTOOL_EXE bpftool)
endif()

# mdread: Markdown rendering library (Rust cdylib, installed via pkg-config)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MDREAD REQUIRED mdread)
add_library(mdread SHARED IMPORTED GLOBAL)
set_target_properties(mdread PROPERTIES
    IMPORTED_LOCATION "${MDREAD_LINK_LIBRARIES}"
    INTERFACE_INCLUDE_DIRECTORIES "${MDREAD_INCLUDE_DIRS}"
    INTERFACE_COMPILE_OPTIONS "${MDREAD_CFLAGS_OTHER}"
)

add_subdirectory(src)
