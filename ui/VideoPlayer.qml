// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtMultimedia

VideoOutput {
    id: output
    required property var project
    property bool paused: false
    property bool ready: false
    readonly property string failure: player.errorString
    fillMode: [VideoOutput.PreserveAspectFit, VideoOutput.PreserveAspectCrop,
               VideoOutput.Stretch][project.mode ?? 0]
    onPausedChanged: paused ? player.pause() : player.play()
    Connections {
        target: output.videoSink
        enabled: !output.ready
        function onVideoFrameChanged() {
            if (player.hasVideo) {
                output.ready = true
                console.info("Video frame received")
            }
        }
    }
    MediaPlayer {
        id: player
        videoOutput: output
        audioOutput: AudioOutput {
            volume: (output.project.volume ?? 100) / 100
            muted: output.project.muted ?? true
        }
        loops: MediaPlayer.Infinite
        source: output.project.source
        Component.onCompleted: play()
    }
}
