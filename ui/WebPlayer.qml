// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtWebEngine

Item {
    id: root
    required property var project
    property bool paused: false
    property bool ready: false
    property string failure
    readonly property real level: (project.volume ?? 100) / 100
    function sendVolume() {
        if (ready)
            view.runJavaScript("window.frames[0]?.postMessage({bridgeVolume:" +
                               JSON.stringify(level) + "}, '*')")
    }
    onLevelChanged: sendVolume()
    onReadyChanged: sendVolume()
    // Folder View sits above the wallpaper. Observe the desktop window
    // without grabbing clicks, wheel events, drags or keyboard focus.
    readonly property bool desktop: !!project.request
    Item {
        parent: root.Window.contentItem
        anchors.fill: parent
        z: 10000
        visible: root.desktop && root.ready && !root.paused && !root.failure
        HoverHandler {
            id: hover
            blocking: false
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            // Qt also reports synthetic hover updates on a repaint.
            readonly property point position: point.position
            onPositionChanged: if (hovered) motion.schedule()
            onHoveredChanged: {
                if (hovered) motion.schedule()
                else {
                    motion.stop()
                    if (root.ready && !root.paused) root.sendMotion(null)
                }
            }
        }
    }
    Timer {
        id: motion
        interval: 16
        function schedule() { if (!running) start() }
        onTriggered: {
            if (!hover.hovered || root.paused || !root.ready || !view.width || !view.height) return
            const p = view.mapFromItem(hover.parent, hover.position)
            root.sendMotion([p.x / view.width, p.y / view.height])
        }
    }
    function sendMotion(position) {
        // Only a normalized position in this display or a leave notification.
        view.runJavaScript("window.frames[0]?.postMessage({bridgeMotion:" +
                           JSON.stringify(position) + "}, '*')")
    }
    WebEngineView {
        id: view
        anchors.fill: parent
        profile: WebEngineProfile {
            offTheRecord: true
            onDownloadRequested: download => download.cancel()
        }
        audioMuted: root.paused || !root.level || (root.project.muted ?? true)
        settings {
            localContentCanAccessRemoteUrls: false
            localContentCanAccessFileUrls: false
            javascriptCanOpenWindows: false
            javascriptCanAccessClipboard: false
            // A muted preview can be unmuted from outside the web page.
            playbackRequiresUserGesture: root.desktop && (root.project.muted ?? true)
            webGLEnabled: true
            fullScreenSupportEnabled: false
            focusOnNavigationEnabled: false
            dnsPrefetchEnabled: false
        }
        onNavigationRequested: request => {
            if (request.url.toString() !== root.project.source && request.url.toString() !== "about:srcdoc")
                request.reject()
        }
        onFileDialogRequested: request => { request.accepted = true; request.dialogReject() }
        onJavaScriptDialogRequested: request => { request.accepted = true; request.dialogReject() }
        onContextMenuRequested: request => { request.accepted = true }
        onFeaturePermissionRequested: (origin, feature) => grantFeaturePermission(origin, feature, false)
        onLoadingChanged: info => {
            if (info.status === WebEngineView.LoadFailedStatus)
                root.failure = "Could not load the local web wallpaper."
        }
        onRenderProcessTerminated: () => root.failure = "The web wallpaper process stopped."
        onTitleChanged: {
            if (title === "bridge-error") root.failure = "Web wallpaper script failed. Check WebGL or missing assets."
            if (title === "bridge-ready" && !root.failure) {
                root.ready = true
                console.info("Web frame received")
            }
        }
        Component.onCompleted: url = root.project.source
    }
    // WebEngine only freezes hidden views. Retain the last frame for a
    // manually paused preview, even while the application stays visible.
    Image {
        id: still
        anchors.fill: parent
        visible: root.paused && !view.visible
        cache: false
    }
    function freeze() {
        view.visible = false
        view.lifecycleState = WebEngineView.LifecycleState.Frozen
    }
    onPausedChanged: {
        if (!paused) {
            view.lifecycleState = WebEngineView.LifecycleState.Active
            view.visible = true
            still.source = ""
        } else if (project.request || !view.grabToImage(result => {
            if (root.paused) {
                still.source = result.url
                root.freeze()
            }
        })) {
            root.freeze()
        }
    }
}
