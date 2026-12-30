// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import BridgeScene 1.0 as Renderer

Renderer.SceneViewer {
    required property var project
    property bool paused: false
    property bool ready: false
    property string failure
    assets: project.assets
    source: project.source
    fps: project.fps ?? 30
    fillMode: [Renderer.SceneViewer.ASPECTFIT, Renderer.SceneViewer.ASPECTCROP,
               Renderer.SceneViewer.STRETCH][project.mode ?? 0]
    muted: project.muted ?? true
    systemAudioCapture: project.reactive ?? false
    onPausedChanged: paused ? pause() : play()
    onFirstFrame: {
        ready = true
        console.info("Scene frame received")
    }
    onSceneLoadFailed: reason => failure = reason || "Could not render this scene."
    Component.onCompleted: {
        setAcceptHover(true)
        setAcceptMouse(true)
        play()
    }
}
