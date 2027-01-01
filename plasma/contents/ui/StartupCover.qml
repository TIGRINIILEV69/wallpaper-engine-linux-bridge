// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtCore

Rectangle {
    id: cover
    required property var project
    required property var backend
    readonly property bool ready: !!backend?.ready && !backend.failure
    readonly property string frameName: project?.type === "scene"
        ? "wallpaper-bridge/" + Qt.md5(project.source + "|" + (project.mode ?? 0)) + ".jpg" : ""
    readonly property url cachedFrame: frameName
        ? StandardPaths.locate(StandardPaths.GenericCacheLocation, frameName) : ""
    readonly property string preview: project?.preview?.startsWith("file:///") ? project.preview : ""

    color: "#101116"
    visible: opacity > 0
    states: State {
        name: "playing"
        when: cover.ready
        PropertyChanges { cover.opacity: 0 }
    }
    transitions: Transition {
        to: "playing"
        NumberAnimation { property: "opacity"; duration: 280; easing.type: Easing.InOutQuad }
    }

    Image {
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        cache: false
        asynchronous: !cover.cachedFrame.toString()
        sourceSize: Qt.size(1920, 1920)
        source: cover.visible ? cover.cachedFrame.toString() || cover.preview : ""
    }

    // Capture only the scene item, once it has settled. Desktop icons, windows
    // and the cover itself are outside this subtree.
    Timer {
        interval: 600
        running: cover.ready && !!cover.frameName && !cover.cachedFrame.toString()
        onTriggered: {
            const item = cover.backend
            const destination = Qt.resolvedUrl(StandardPaths.writableLocation(
                StandardPaths.GenericCacheLocation) + "/" + cover.frameName)
            const scale = Math.min(1, 1920 / Math.max(item.width, item.height))
            item.grabToImage(result => {
                if (item === cover.backend && cover.ready)
                    result.saveToFile(destination)
            }, Qt.size(Math.round(item.width * scale), Math.round(item.height * scale)))
        }
    }
}
