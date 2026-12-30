// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: win
    required property var project
    width: 960
    height: 540
    minimumWidth: 480
    minimumHeight: 270
    visible: true
    color: "#101119"
    title: project.title + "  ·  Wallpaper Bridge"
    Shortcut { sequence: "Escape"; onActivated: win.close() }
    Shortcut { sequence: "Space"; onActivated: win.togglePlayback() }
    readonly property var backend: player.item
    function togglePlayback() {
        if (backend) backend.paused = !backend.paused
    }
    Loader {
        id: player
        anchors.fill: parent
        Component.onCompleted: setSource(win.project.type === "video" ? "VideoPlayer.qml"
                                        : win.project.type === "web" ? "WebPlayer.qml" : "Scene.qml",
                                        { project: win.project })
    }
    Label {
        anchors.centerIn: parent
        width: parent.width - 80
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        color: "white"
        font.pixelSize: 16
        visible: text.length > 0
        text: player.status === Loader.Error ? (win.project.type === "web" ? "Install Qt WebEngine for web playback."
                                              : "Cannot load the preview renderer. Check support in About.")
            : !win.backend ? "Opening…" : win.backend.failure || (win.backend.ready ? "" : "Loading wallpaper…")
    }
    HoverHandler { id: hover }
    Button {
        visible: !!win.backend && win.backend.ready && (hover.hovered || win.backend.paused)
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 20
        text: win.backend?.paused ? "Resume" : "Pause"
        onClicked: win.togglePlayback()
    }
}
