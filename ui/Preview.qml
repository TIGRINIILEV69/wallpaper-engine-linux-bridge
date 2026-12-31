// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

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
    property bool muted: project.muted ?? true
    readonly property var playback: Object.assign({}, project, { volume: volume.value, muted: muted })
    function togglePlayback() {
        if (backend) backend.paused = !backend.paused
    }
    Loader {
        id: player
        anchors.fill: parent
        Component.onCompleted: setSource(win.project.type === "video" ? "VideoPlayer.qml"
                                        : win.project.type === "web" ? "WebPlayer.qml" : "Scene.qml",
                                        { project: Qt.binding(() => win.playback) })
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
    component PlaybackButton: Button {
        id: button
        implicitWidth: 76
        implicitHeight: 34
        hoverEnabled: true
        background: Rectangle {
            radius: 7
            color: button.down ? "#ae1d42" : button.hovered ? "#42424e" : "#30313b"
            border.color: button.visualFocus ? "#ff6988" : "transparent"
        }
        contentItem: Label {
            text: button.text
            color: "white"
            font.pixelSize: 14
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }
    Rectangle {
        visible: !!win.backend && win.backend.ready && (hover.hovered || volume.pressed || win.backend.paused)
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 20
        width: controls.implicitWidth + 24
        height: controls.implicitHeight + 12
        radius: 12
        color: "#eb191a21"
        RowLayout {
            id: controls
            anchors.centerIn: parent
            spacing: 10
            PlaybackButton {
                text: win.backend?.paused ? "Resume" : "Pause"
                onClicked: win.togglePlayback()
            }
            PlaybackButton {
                text: win.muted ? "Unmute" : "Mute"
                onClicked: win.muted = !win.muted
            }
            VolumeSlider {
                id: volume
                Layout.preferredWidth: 150
                value: win.project.volume ?? 100
                onMoved: if (value > 0) win.muted = false
            }
            Label {
                Layout.preferredWidth: 44
                horizontalAlignment: Text.AlignRight
                text: Math.round(volume.value) + "%"
                color: "white"
            }
        }
    }
}
