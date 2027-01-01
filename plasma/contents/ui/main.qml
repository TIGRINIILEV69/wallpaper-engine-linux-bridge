// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.plasma.plasmoid

WallpaperItem {
    id: root
    // These two objects expose keys resolved at runtime by KConfig and Loader.
    readonly property var settings: configuration
    readonly property var windowState: fullscreen.item
    readonly property string encoded: settings?.Project || ""
    property var project: null
    property string loadedProject
    property string errorMessage
    readonly property var backend: player.item

    function report(status) {
        if (project && loadedProject === encoded) {
            settings.Playback = project.request + "|" + status
            console.info("Wallpaper Bridge", project.type, status)
        }
    }
    function reportPlayer() {
        if (!backend) return
        if (backend.failure) {
            errorMessage = backend.failure
            report("error")
        } else if (backend.ready) {
            report(backend.paused ? "paused" : "playing")
        }
    }
    function loadProject() {
        loadedProject = encoded
        player.active = false
        project = null
        errorMessage = ""
        if (!encoded) return
        try {
            const candidate = JSON.parse(encoded)
            if (!["scene", "video", "web"].includes(candidate.type) || !candidate.source.startsWith("file:///"))
                throw Error()
            project = candidate
        } catch (_) {
            errorMessage = "Open Wallpaper Bridge and choose a valid local wallpaper."
            return
        }
        report("loading")
        player.setSource(project.type === "scene" ? "Scene.qml" : project.type === "web" ? "WebPlayer.qml" : "VideoPlayer.qml", {project: project})
        player.active = true
    }
    onEncodedChanged: Qt.callLater(loadProject)
    Component.onCompleted: Qt.callLater(loadProject)

    Rectangle { anchors.fill: parent; color: "#101116" }
    Loader {
        id: fullscreen
        active: !!root.project?.pauseFullscreen
        source: "Fullscreen.qml"
    }
    Loader {
        id: player
        anchors.fill: parent
        active: false
        asynchronous: true
        onLoaded: root.reportPlayer()
        onStatusChanged: {
            if (status === Loader.Error) {
                root.errorMessage = "Player unavailable. Check the renderer in Wallpaper Bridge."
                root.report("error")
            }
        }
    }
    Binding {
        target: root.backend
        property: "paused"
        value: !!root.windowState?.covered
        when: !!root.backend?.ready
    }
    Connections {
        target: root.backend
        function onReadyChanged() { root.reportPlayer() }
        function onPausedChanged() { root.reportPlayer() }
        function onFailureChanged() { root.reportPlayer() }
    }
    // Keep the player rendering under the cover. Hiding it can prevent the
    // scene graph from creating the very first frame we are waiting for.
    StartupCover {
        anchors.fill: parent
        project: root.project
        backend: root.backend
    }
    Timer {
        interval: 3000
        running: !root.encoded
        onTriggered: root.errorMessage = "Select a wallpaper in Wallpaper Bridge."
    }
    Text {
        anchors.centerIn: parent
        width: parent.width * 0.75
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        color: "white"
        text: root.errorMessage
    }
}
