cmake_minimum_required(VERSION 3.19)

project(tabliato VERSION 1.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt 6.2 is the oldest Qt 6 shipped by the distributions Tabliato targets (Ubuntu 22.04, Linux Mint 21):
# do not use an API newer than 6.2.
find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Xml Network Multimedia Svg)

# ── Poppler (Qt 6 frontend) ──────────────────────────────────────────────────────
# Either the distribution's poppler-qt6 (Ubuntu 24.04, Debian 12, MSYS2...), or the static one built by
# bin/linux/build-poppler.sh for distributions that do not package it: -DPOPPLER_QT6_PREFIX=build-deps/poppler-qt6.
set(POPPLER_QT6_PREFIX "" CACHE PATH "Prefix of a poppler-qt6 built by bin/linux/build-poppler.sh (empty: the system one)")
if(NOT WIN32 AND NOT POPPLER_QT6_PREFIX AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/build-deps/poppler-qt6/lib/libpoppler-qt6.a")
    set(POPPLER_QT6_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/build-deps/poppler-qt6" CACHE PATH "" FORCE)
endif()

add_library(poppler_qt6 INTERFACE)
if(POPPLER_QT6_PREFIX)
    # Static libraries: their own dependencies are linked here, from the system (all part of a desktop installation).
    find_package(Freetype REQUIRED)
    find_package(Fontconfig REQUIRED)
    find_package(JPEG REQUIRED)
    find_package(PNG REQUIRED)
    find_package(ZLIB REQUIRED)
    find_package(Threads REQUIRED)
    target_include_directories(poppler_qt6 INTERFACE "${POPPLER_QT6_PREFIX}/include/poppler/qt6")
    target_link_libraries(poppler_qt6 INTERFACE
        "${POPPLER_QT6_PREFIX}/lib/libpoppler-qt6.a"
        "${POPPLER_QT6_PREFIX}/lib/libpoppler.a"
        Qt6::Core Qt6::Gui Qt6::Xml
        Freetype::Freetype Fontconfig::Fontconfig JPEG::JPEG PNG::PNG ZLIB::ZLIB Threads::Threads)
    message(STATUS "Poppler: static poppler-qt6 from ${POPPLER_QT6_PREFIX}")
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(POPPLER_QT6 REQUIRED IMPORTED_TARGET poppler-qt6)
    target_link_libraries(poppler_qt6 INTERFACE PkgConfig::POPPLER_QT6)
    message(STATUS "Poppler: system poppler-qt6 ${POPPLER_QT6_VERSION}")
endif()

# ── Application ──────────────────────────────────────────────────────────────────
file(GLOB TABLIATO_SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB TABLIATO_HEADERS CONFIGURE_DEPENDS header/*.h)

add_executable(tabliato ${TABLIATO_SOURCES} ${TABLIATO_HEADERS} Ressources.qrc)

target_include_directories(tabliato PRIVATE header)
target_compile_definitions(tabliato PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(tabliato PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Xml Qt6::Network Qt6::Multimedia Qt6::Svg
    poppler_qt6)

if(WIN32)
    set_target_properties(tabliato PROPERTIES WIN32_EXECUTABLE ON)
endif()

add_subdirectory(packaging)
