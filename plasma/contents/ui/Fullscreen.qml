// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.taskmanager as Tasks
import org.kde.kwindowsystem

Item {
    id: monitor
    property bool fullscreen: false
    readonly property bool covered: fullscreen && !KWindowSystem.showingDesktop
    Tasks.ActivityInfo { id: activities }
    Tasks.VirtualDesktopInfo { id: desktops }
    Tasks.TasksModel {
        id: windows
        groupMode: Tasks.TasksModel.GroupDisabled
        filterByScreen: true
        screenGeometry: Qt.rect(monitor.Screen.virtualX, monitor.Screen.virtualY,
                                monitor.Screen.width, monitor.Screen.height)
        filterByActivity: true
        activity: activities.currentActivity
        filterByVirtualDesktop: true
        virtualDesktop: desktops.currentDesktop
        filterMinimized: true
        filterHidden: true
        onCountChanged: refresh.restart()
        onDataChanged: refresh.restart()
        onModelReset: refresh.restart()
    }
    Timer {
        id: refresh
        interval: 80
        running: true
        onTriggered: {
            for (let row = 0; row < windows.count; ++row) {
                const index = windows.index(row, 0)
                if (windows.data(index, Tasks.AbstractTasksModel.IsFullScreen)) {
                    monitor.fullscreen = true
                    return
                }
            }
            monitor.fullscreen = false
        }
    }
}
