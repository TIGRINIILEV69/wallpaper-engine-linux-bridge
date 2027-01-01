# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.22)
project(WallpaperBridge VERSION 0.3.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
include(GNUInstallDirs)
find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Concurrent Multimedia DBus)

add_library(bridge STATIC src/catalog.cpp src/plasma.cpp src/controller.cpp src/desktop.cpp src/web.cpp)
target_include_directories(bridge PUBLIC src)
target_compile_definitions(bridge PUBLIC BRIDGE_VERSION="${PROJECT_VERSION}")
target_link_libraries(bridge PUBLIC Qt6::Gui Qt6::DBus Qt6::Concurrent)

add_executable(wallpaper-bridge src/main.cpp)
target_link_libraries(wallpaper-bridge PRIVATE bridge Qt6::Quick
                      Qt6::QuickControls2 Qt6::Multimedia)
# Qt directory imports let Plasma load a locally built module without changes
# to its global search path. Preview and desktop share the same player.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ui/Scene.qml)
file(READ ui/Scene.qml scene)
string(REPLACE "import BridgeScene 1.0" "import \"BridgeScene\"" desktop_scene "${scene}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/DesktopScene.qml" "${desktop_scene}")
function(bridge_resources target)
    qt_add_resources(${target} interface PREFIX "/" FILES
        ui/Main.qml ui/Preview.qml ui/VolumeSlider.qml ui/Scene.qml ui/VideoPlayer.qml ui/WebPlayer.qml assets/icon.svg
        plasma/metadata.json plasma/web.json plasma/contents/config/main.xml plasma/contents/ui/main.qml
        plasma/contents/ui/config.qml plasma/contents/ui/Fullscreen.qml plasma/contents/ui/StartupCover.qml
        LICENSE THIRD_PARTY_LICENSES.md)
    qt_add_resources(${target} adapters PREFIX "/ui" BASE "${CMAKE_CURRENT_BINARY_DIR}" FILES
        "${CMAKE_CURRENT_BINARY_DIR}/DesktopScene.qml")
endfunction()
bridge_resources(wallpaper-bridge)
install(TARGETS wallpaper-bridge RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE THIRD_PARTY_LICENSES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/wallpaper-bridge)
install(FILES LICENSES/glad-0.1.33.txt DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/wallpaper-bridge/LICENSES)
install(FILES README.md CHANGELOG.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/wallpaper-bridge)
install(FILES docs/BUILDING.md DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/wallpaper-bridge/docs)
install(FILES packaging/io.github.wallpaperbridge.Bridge.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/icon.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
        RENAME io.github.wallpaperbridge.Bridge.svg)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(bridge-tests tests/tests.cpp)
    target_link_libraries(bridge-tests PRIVATE bridge Qt6::Test)
    bridge_resources(bridge-tests)
    add_test(NAME bridge-tests COMMAND bridge-tests)

    add_executable(bridge-ui-tests tests/ui.cpp)
    target_link_libraries(bridge-ui-tests PRIVATE bridge Qt6::Test Qt6::Quick Qt6::QuickControls2)
    bridge_resources(bridge-ui-tests)
    add_test(NAME bridge-ui-tests COMMAND bridge-ui-tests)
    add_executable(bridge-plasma-smoke EXCLUDE_FROM_ALL tests/plasma-smoke.cpp)
    target_link_libraries(bridge-plasma-smoke PRIVATE bridge Qt6::Test Qt6::Quick Qt6::QuickControls2)
    # Only the optional test in an isolated virtual compositor drives a pointer.
    find_package(KWayland QUIET)
    if(TARGET Plasma::KWaylandClient)
        target_compile_definitions(bridge-plasma-smoke PRIVATE BRIDGE_POINTER_TEST)
        target_link_libraries(bridge-plasma-smoke PRIVATE Plasma::KWaylandClient)
    endif()
    bridge_resources(bridge-plasma-smoke)
endif()
