// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import BridgeScene 1.0 as Renderer

Renderer.SceneViewer {
    required property var project
    property bool paused: false
    property bool ready: false
    property string failure
    assets: project.assets
    fps: project.fps ?? 30
    fillMode: [Renderer.SceneViewer.ASPECTFIT, Renderer.SceneViewer.ASPECTCROP,
               Renderer.SceneViewer.STRETCH][project.mode ?? 0]
    volume: (project.volume ?? 100) / 100
    muted: project.muted ?? true
    systemAudioCapture: project.reactive ?? false
    onPausedChanged: paused ? pause() : play()
    onFirstFrame: {
        ready = true
        console.info("Scene frame received")
    }
    onSceneLoadFailed: reason => failure = reason || "Could not render this scene."
    Component.onCompleted: {
        // Winter / anime 4K HDR: the renderer draws this fluid/pulse layer
        // as a flashing opaque rectangle. Filter it before loading the scene.
        if (project.source.toString().endsWith("/workshop/content/431960/2997239055/scene.json"))
            setHidePattern("ANIUP33333")
        source = project.source
        setAcceptHover(true)
        setAcceptMouse(true)
        play()
    }
}
