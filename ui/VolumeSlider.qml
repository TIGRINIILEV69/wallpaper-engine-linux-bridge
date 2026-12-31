// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls

Slider {
    id: control
    objectName: "volume"
    Accessible.name: "Wallpaper volume"
    from: 0
    to: 100
    stepSize: 1
    snapMode: Slider.SnapAlways
    value: 100
    implicitHeight: 30
    leftPadding: 0
    rightPadding: 0
    hoverEnabled: true

    background: Rectangle {
        x: control.leftPadding + control.handle.width / 2
        y: (control.height - height) / 2
        width: control.availableWidth - control.handle.width
        height: 5
        radius: 3
        color: "#494956"
        Rectangle {
            anchors.left: parent.left
            width: parent.width * control.position
            height: parent.height
            radius: parent.radius
            color: "#ff5279"
        }
    }
    handle: Rectangle {
        width: 16
        height: 16
        radius: 8
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: (control.height - height) / 2
        color: control.pressed ? "#ffafbf" : "#ffffff"
        border.width: control.visualFocus || control.hovered ? 3 : 1
        border.color: "#ff5279"
    }
}
