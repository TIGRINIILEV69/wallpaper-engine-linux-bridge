// SPDX-License-Identifier: GPL-2.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtCore

ApplicationWindow {
    id: win
    required property var bridge
    width: 1220
    height: 790
    minimumWidth: 850
    minimumHeight: 580
    visible: true
    title: "Wallpaper Bridge"
    color: "#101116"
    font.pixelSize: 14
    readonly property color ink: "#f4f4fa"
    readonly property color muted: "#a6a7b6"
    readonly property color line: "#30313b"
    readonly property color surface: "#191a21"
    readonly property color rose: "#ff6988"
    palette {
        window: "#191a21"
        windowText: win.ink
        text: win.ink
        buttonText: win.ink
        base: "#15161d"
        button: "#272831"
        mid: win.line
        dark: win.muted
        highlight: "#ae1d42"
        highlightedText: "white"
        placeholderText: win.muted
    }
    property string origin: "All"
    property string selectedFolder
    property string selectedScreen
    Settings {
        category: "Library"
        property alias lastProject: win.selectedFolder
        property alias lastDisplay: win.selectedScreen
        property alias wallpaperVolume: volume.value
    }
    readonly property var results: {
        const query = search.text.trim().toLowerCase()
        const type = kinds.currentIndex > 0 ? kinds.currentText.toLowerCase() : ""
        return bridge.items.filter(p => (origin === "All" || p.origin === origin)
                                   && (!type || type === p.type)
                                   && p.title.toLowerCase().includes(query))
    }
    readonly property var project: results.find(p => p.folder === selectedFolder) || results[0] || null
    readonly property bool scene: project?.type === "scene"
    readonly property bool video: project?.type === "video"
    readonly property bool web: project?.type === "web"
    readonly property bool playerInstalled: web ? bridge.webEnabled : bridge.desktopEnabled
    readonly property bool supported: (scene || video || web) && !project?.problem
    readonly property string displayName: bridge.screens.includes(selectedScreen)
                                          ? selectedScreen : (bridge.screens[0] || "")
    readonly property string reason: {
        if (!project) return ""
        if (project.problem) return project.problem
        if (web && !bridge.webAvailable)
            return "Install Qt WebEngine for web wallpapers (qt6-webengine on Arch), then restart Bridge."
        if (scene && !bridge.scenePreview)
            return "Scene support is missing. Open About for setup instructions. Videos work without it."
        return bridge.desktopIssue
    }
    function applySelection() {
        if (!project || reason || !displayName) return
        bridge.apply(project.folder, displayName, placement.currentIndex, parseInt(fps.currentText),
                     pause.checked, mute.checked, scene && reactive.checked, volume.value)
    }
    function choose(item) {
        selectedFolder = item.folder
        library.currentIndex = results.findIndex(p => p.folder === item.folder)
    }
    function openWorkshop() {
        Qt.openUrlExternally("https://steamcommunity.com/app/431960/workshop/")
    }
    Shortcut { sequences: [StandardKey.Find]; onActivated: search.forceActiveFocus() }
    Shortcut { sequences: [StandardKey.Refresh]; onActivated: win.bridge.refresh() }
    component Caption: Label {
        color: win.muted
        font.pixelSize: 13
        textFormat: Text.PlainText
    }
    component Rule: Rectangle {
        Layout.fillWidth: true
        implicitHeight: 1
        color: win.line
    }
    component ActionButton: Button {
        id: btn
        property bool primary: false
        property bool active: false
        property bool quiet: false
        hoverEnabled: true
        focusPolicy: Qt.StrongFocus
        font.weight: Font.DemiBold
        font.pixelSize: 13
        padding: 9
        leftPadding: 13
        rightPadding: 13
        implicitHeight: 36
        opacity: enabled ? 1 : 0.47
        palette.buttonText: primary ? "white" : active ? "#ff8da5" : quiet && !hovered ? win.muted : win.ink
        icon.color: palette.buttonText
        icon.width: 17
        icon.height: 17
        spacing: 7
        background: Rectangle {
            radius: 8
            color: btn.primary ? (btn.down ? "#b81240" : btn.hovered ? "#fa3863" : "#df1d4b")
                               : btn.active ? "#40202e" : btn.hovered ? "#343540"
                               : btn.quiet ? "transparent" : "#262730"
            border.width: btn.visualFocus || !(btn.primary || btn.quiet || btn.active) ? 1 : 0
            border.color: btn.visualFocus ? win.rose : "#383944"
        }
    }
    component Choice: ComboBox {
        id: choice
        implicitHeight: 36
        font.pixelSize: 13
        background: Rectangle {
            radius: 8
            color: choice.hovered ? "#30313b" : "#24252e"
            border.color: choice.visualFocus ? win.rose : "#383944"
        }
    }
    component Toggle: Switch {
        id: toggle
        Layout.fillWidth: true
        implicitHeight: 30
        leftPadding: 0
        rightPadding: 0
        indicator: Rectangle {
            x: toggle.width - width
            anchors.verticalCenter: parent.verticalCenter
            width: 35; height: 20; radius: 10
            color: toggle.checked ? "#e82855" : "#444651"
            border.color: toggle.visualFocus ? "white" : "transparent"
            Rectangle {
                x: toggle.checked ? 17 : 3
                y: 3; width: 14; height: 14; radius: 7
                color: "white"
                Behavior on x { NumberAnimation { duration: 100 } }
            }
        }
        contentItem: Label {
            text: toggle.text
            color: "#dddde7"
            font.pixelSize: 14
            verticalAlignment: Text.AlignVCenter
            rightPadding: 45
        }
    }
    header: Rectangle {
        height: 68
        color: "#15161c"
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 24
            anchors.rightMargin: 24
            spacing: 12
            Image { source: "qrc:/assets/icon.svg"; sourceSize.width: 36; sourceSize.height: 36 }
            Label { text: "Wallpaper Bridge"; font.pixelSize: 19; font.weight: Font.Bold }
            Item { Layout.fillWidth: true }
            ActionButton {
                text: "About"
                quiet: true
                onClicked: about.open()
            }
            Rectangle {
                visible: win.width >= 950
                implicitWidth: 7; implicitHeight: 7; radius: 4
                color: win.bridge.engine ? "#64dab0" : "#ebad61"
            }
            Caption { visible: win.width >= 950; text: win.bridge.engine ? "Steam library detected" : "Locate Wallpaper Engine" }
            ActionButton {
                text: win.bridge.warnings.length ? "Folders  •" : "Folders"
                icon.name: "document-open-folder"
                onClicked: folders.open()
            }
            ActionButton {
                text: "Steam Workshop  ↗"
                onClicked: win.openWorkshop()
            }
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: win.line }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 24
            Layout.rightMargin: 14
            Layout.topMargin: 22
            spacing: 16
            RowLayout {
                Layout.fillWidth: true
                Layout.rightMargin: 10
                spacing: 10
                Label { text: "Library"; font.pixelSize: 26; font.bold: true }
                Caption { text: win.results.length; font.pixelSize: 16 }
                Item { Layout.fillWidth: true }
                TextField {
                    id: search
                    objectName: "search"
                    Layout.preferredWidth: Math.min(256, win.width * 0.22)
                    Layout.preferredHeight: 36
                    placeholderText: "Search wallpapers"
                    selectByMouse: true
                    leftPadding: 12
                    rightPadding: 31
                    background: Rectangle {
                        radius: 8; color: win.surface
                        border.color: search.activeFocus ? win.rose : win.line
                    }
                    ToolButton {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        visible: search.text.length > 0
                        text: "×"
                        Accessible.name: "Clear search"
                        onClicked: search.clear()
                    }
                }
                ActionButton {
                    text: "↻"
                    Accessible.name: "Refresh"
                    font.pixelSize: 20
                    display: AbstractButton.TextOnly
                    enabled: !win.bridge.busy
                    implicitWidth: 38
                    leftPadding: 8; rightPadding: 8
                    onClicked: win.bridge.refresh()
                    ToolTip.visible: hovered
                    ToolTip.text: "Refresh library (F5)"
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.rightMargin: 10
                spacing: 2
                Repeater {
                    model: ["All", "Workshop", "Built-in", "Local"]
                    delegate: ActionButton {
                        required property string modelData
                        text: modelData
                        quiet: true
                        active: modelData === win.origin
                        leftPadding: win.width < 1000 ? 8 : 13
                        rightPadding: leftPadding
                        onClicked: win.origin = modelData
                    }
                }
                Item { Layout.fillWidth: true }
                Choice {
                    id: kinds
                    model: ["All types", "Scene", "Video", "Web"]
                    Layout.preferredWidth: 115
                }
            }
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                GridView {
                    id: library
                    objectName: "library"
                    anchors.fill: parent
                    clip: true
                    model: win.results
                    cellWidth: Math.floor(width / Math.max(2, Math.floor(width / 227)))
                    cellHeight: Math.floor((cellWidth - 14) * 9 / 16) + 60
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { width: 9 }
                    onModelChanged: positionViewAtBeginning()
                    Keys.onReturnPressed: if (currentIndex >= 0) win.choose(win.results[currentIndex])
                    Keys.onSpacePressed: if (currentIndex >= 0) win.choose(win.results[currentIndex])
                    delegate: Item {
                        id: tile
                        required property int index
                        required property var modelData
                        readonly property bool selected: win.project?.folder === modelData.folder
                        width: library.cellWidth
                        height: library.cellHeight
                        Rectangle {
                            anchors.fill: parent
                            anchors.rightMargin: 14
                            anchors.bottomMargin: 14
                            radius: 10
                            color: tile.selected ? "#301d29" : pointer.containsMouse ? "#262831" : win.surface
                            border.color: tile.selected ? win.rose : tile.activeFocus ? "white" : win.line
                            border.width: tile.selected ? 2 : 1
                            Rectangle {
                                id: cover
                                anchors { top: parent.top; left: parent.left; right: parent.right; margins: 4 }
                                height: parent.height - 46
                                color: "#24252f"
                                radius: 7
                                clip: true
                                Caption {
                                    anchors.centerIn: parent
                                    visible: art.status === Image.Null || art.status === Image.Error
                                    text: "No cover"
                                }
                                Image {
                                    id: art
                                    anchors.fill: parent
                                    source: tile.modelData.preview
                                    // Some GIF covers start with a blank frame.
                                    currentFrame: frameCount > 1 ? 1 : 0
                                    sourceSize.width: 512
                                    asynchronous: true
                                    fillMode: Image.PreserveAspectCrop
                                }
                                Rectangle {
                                    x: 8; y: 8
                                    width: kind.width + 16; height: 22; radius: 5
                                    color: "#ce111219"
                                    Label {
                                        id: kind
                                        anchors.centerIn: parent
                                        textFormat: Text.PlainText
                                        text: tile.modelData.type.slice(0, 14).toUpperCase()
                                        font.pixelSize: 10; font.weight: Font.Bold; font.letterSpacing: 0.8
                                    }
                                }
                            }
                            Label {
                                anchors { top: cover.bottom; bottom: parent.bottom; left: parent.left; right: parent.right; leftMargin: 13; rightMargin: 13 }
                                verticalAlignment: Text.AlignVCenter
                                font.weight: Font.DemiBold
                                text: tile.modelData.title
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                            }
                            MouseArea {
                                id: pointer
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                hoverEnabled: true
                                onClicked: {
                                    library.forceActiveFocus()
                                    library.currentIndex = tile.index
                                    win.selectedFolder = tile.modelData.folder
                                }
                            }
                            Accessible.role: Accessible.Button
                            Accessible.name: tile.modelData.title
                            Accessible.onPressAction: win.choose(tile.modelData)
                        }
                    }
                }
                ColumnLayout {
                    anchors.centerIn: parent
                    width: parent.width - 40
                    visible: !win.results.length
                    spacing: 12
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        font.pixelSize: 20
                        font.bold: true
                        text: win.bridge.busy ? "Checking Steam…" : win.bridge.items.length
                               ? "No matches" : "Add your wallpapers"
                    }
                    Caption {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        visible: !win.bridge.busy
                        text: win.bridge.items.length ? "Try another search or clear the filters."
                            : "Install Wallpaper Engine through Steam, or pick a library or project folder."
                    }
                    ActionButton {
                        Layout.alignment: Qt.AlignHCenter
                        visible: !win.bridge.busy
                        text: win.bridge.items.length ? "Clear filters" : "Add folder"
                        onClicked: {
                            if (!win.bridge.items.length) { picker.open(); return }
                            win.origin = "All"
                            kinds.currentIndex = 0
                            search.clear()
                        }
                    }
                }
            }
        }
        Rectangle { Layout.fillHeight: true; implicitWidth: 1; color: win.line }
        Rectangle {
            Layout.preferredWidth: Math.min(405, Math.max(315, win.width * 0.31))
            Layout.fillHeight: true
            color: win.surface
            Flickable {
                id: details
                anchors.fill: parent
                anchors.bottomMargin: actions.implicitHeight + 24
                contentWidth: width
                contentHeight: settings.implicitHeight + 44
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}
                ColumnLayout {
                    id: settings
                    x: 22; y: 22
                    width: details.width - 44
                    spacing: win.height < 810 ? 8 : 12
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(width * 9 / 16, win.height * 0.235)
                        color: "#0c0d12"
                        clip: true
                        visible: !!win.project
                        AnimatedImage {
                            id: poster
                            anchors.fill: parent
                            source: win.project?.preview || ""
                            asynchronous: true
                            cache: false
                            paused: !win.active
                            fillMode: Image.PreserveAspectFit
                        }
                        Caption {
                            anchors.centerIn: parent
                            visible: poster.status === Image.Null || poster.status === Image.Error
                            text: "No cover"
                        }
                        ActionButton {
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 10
                            text: "Live preview"
                            icon.name: "media-playback-start"
                            visible: win.supported && (!win.scene || win.bridge.scenePreview) && (!win.web || win.bridge.webAvailable)
                            onClicked: win.bridge.preview(win.project.folder, mute.checked, volume.value)
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: win.project?.title || "No wallpaper selected"
                        font.pixelSize: 21
                        font.bold: true
                        textFormat: Text.PlainText
                        maximumLineCount: 2
                        wrapMode: Text.Wrap
                        elide: Text.ElideRight
                    }
                    Caption {
                        visible: !!win.project
                        text: win.project ? win.project.origin + "   /   " + win.project.type.toUpperCase().slice(0, 14) : ""
                        font.weight: Font.DemiBold
                        color: win.rose
                    }
                    Rule { Layout.topMargin: 3; Layout.bottomMargin: 3 }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Display"; Layout.fillWidth: true }
                        Choice {
                            Layout.preferredWidth: settings.width * 0.53
                            model: win.bridge.screens
                            currentIndex: win.bridge.screens.indexOf(win.displayName)
                            displayText: win.displayName || "Unavailable"
                            enabled: win.bridge.screens.length > 1
                            onActivated: win.selectedScreen = currentText
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: win.supported && !win.web
                        Label { text: "Placement"; Layout.fillWidth: true }
                        Choice {
                            id: placement
                            Layout.preferredWidth: settings.width * 0.53
                            model: ["Fit", "Fill", "Stretch"]
                            currentIndex: 1
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: win.supported && win.scene
                        Label { text: "Frame limit"; Layout.fillWidth: true }
                        Choice {
                            id: fps
                            Layout.preferredWidth: settings.width * 0.53
                            model: ["15 FPS", "24 FPS", "30 FPS", "60 FPS"]
                            currentIndex: 2
                        }
                    }
                    Toggle { id: pause; visible: win.supported; text: "Pause in fullscreen"; checked: true }
                    Toggle {
                        id: mute
                        objectName: "mute"
                        visible: win.supported
                        text: "Mute wallpaper"
                        checked: true
                        ToolTip.visible: hovered
                        ToolTip.text: "Applies when you open a new preview or apply the wallpaper."
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        visible: win.supported
                        spacing: 12
                        Label { text: "Volume" }
                        VolumeSlider {
                            id: volume
                            Layout.fillWidth: true
                            Layout.minimumWidth: 80
                            ToolTip.visible: hovered && mute.checked
                            ToolTip.text: "Turn off Mute wallpaper to hear this volume."
                        }
                        Label {
                            Layout.preferredWidth: 44
                            horizontalAlignment: Text.AlignRight
                            text: Math.round(volume.value) + "%"
                            color: win.rose
                        }
                    }
                    Toggle { id: reactive; visible: win.supported && win.scene; text: "React to system audio" }
                }
            }
            ColumnLayout {
                id: actions
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottomMargin: 16
                anchors.leftMargin: 22
                anchors.rightMargin: 22
                spacing: 5
                Caption {
                    Layout.fillWidth: true
                    text: win.reason || (win.web ? "Runs local HTML and JavaScript. Only open trusted projects. External files and online resources are blocked." : "")
                    visible: text.length > 0
                    wrapMode: Text.Wrap
                    color: "#ebc48f"
                }
                Caption {
                    Layout.fillWidth: true
                    objectName: "playbackNotice"
                    text: win.project?.folder === win.bridge.playbackFolder && win.displayName === win.bridge.playbackDisplay
                          ? win.bridge.playbackStatus : ""
                    visible: text.length > 0
                    wrapMode: Text.Wrap
                    maximumLineCount: 4
                    elide: Text.ElideRight
                    color: win.ink
                }
                ActionButton {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42
                    visible: win.supported
                    primary: true
                    text: win.bridge.applying ? "Starting…" : win.playerInstalled ? "Apply wallpaper" : "Enable & apply"
                    objectName: "apply"
                    enabled: !win.reason && !!win.displayName && !win.bridge.applying
                    onClicked: win.playerInstalled ? win.applySelection() : setup.open()
                }
                ActionButton {
                    Layout.fillWidth: true
                    objectName: "restore"
                    text: "Restore previous wallpaper"
                    quiet: true
                    icon.name: "edit-undo"
                    visible: win.bridge.restorable.includes(win.displayName)
                    onClicked: win.bridge.restore(win.displayName)
                }
            }
        }
    }
    Dialog {
        id: setup
        objectName: "setup"
        anchors.centerIn: parent
        width: 480
        title: "Enable desktop playback?"
        modal: true
        padding: 22
        background: Rectangle { radius: 12; color: win.surface; border.color: win.line }
        contentItem: ColumnLayout {
            spacing: 16
            Label {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                text: "Bridge will install its " + (win.web ? "web wallpaper" : "wallpaper")
                      + " component for your account and apply “"
                      + (win.project?.title || "") + "” on " + win.displayName
                      + ". Your other displays will stay unchanged."
            }
            Caption {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: "No administrator password is needed. Plasma continues playback after you close Bridge. Use Restore previous wallpaper to switch back."
            }
            Caption {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                visible: win.scene
                text: "The scene renderer runs inside Plasma. Only use scenes you trust."
                color: "#ebc48f"
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                ActionButton { text: "Cancel"; onClicked: setup.reject() }
                ActionButton { text: "Enable & apply"; primary: true; onClicked: setup.accept() }
            }
        }
        onAccepted: if (win.bridge.enableDesktop(win.web)) win.applySelection()
    }
    Dialog {
        id: about
        anchors.centerIn: parent
        width: 520
        modal: true
        title: "Wallpaper Bridge   " + Qt.application.version
        standardButtons: Dialog.Close
        padding: 22
        background: Rectangle { radius: 12; color: win.surface; border.color: win.line }
        contentItem: ColumnLayout {
            spacing: 15
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: "An independent Linux application for Wallpaper Engine projects. Unaffiliated with Valve and the developers of Wallpaper Engine."
            }
            Caption {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: "Bridge is free software under GNU GPL version 2 or later, provided without warranty. Built with Qt 6 and KDE Plasma."
            }
            Caption {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: "Optional scene playback uses CaptSilver’s Wallpaper Scene Renderer, based on work by catsout and other contributors (GPL version 2 only)."
            }
            Caption {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: win.bridge.scenePreview ? "#64dab0" : "#ebc48f"
                text: win.bridge.scenePreview ? "Scene renderer detected."
                      : "For scenes, run ./tools/build-renderer.sh --install-user from the Bridge source folder, then refresh. See README.md for dependencies."
            }
            RowLayout {
                ActionButton { text: "License"; onClicked: licenses.open() }
                ActionButton {
                    text: "Renderer source  ↗"
                    onClicked: Qt.openUrlExternally("https://github.com/CaptSilver/wallpaper-scene-renderer")
                }
            }
        }
    }
    Dialog {
        id: licenses
        anchors.centerIn: parent
        width: 685
        height: Math.min(590, win.height - 110)
        title: "License and third-party notices"
        modal: true
        standardButtons: Dialog.Close
        contentItem: ScrollView {
            clip: true
            TextArea {
                text: win.bridge.notices
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                readOnly: true
                selectByMouse: true
            }
        }
    }
    FolderDialog {
        id: picker
        title: "Add Steam library or wallpaper project folder"
        onAccepted: win.bridge.addFolder(selectedFolder)
    }
    Dialog {
        id: folders
        objectName: "folders"
        anchors.centerIn: parent
        width: 590
        height: Math.min(win.height - 100, body.implicitHeight + 168)
        modal: true
        title: "Library folders"
        standardButtons: Dialog.Close
        padding: 22
        background: Rectangle { radius: 12; color: win.surface; border.color: win.line }
        contentItem: ScrollView {
            clip: true
            contentWidth: availableWidth
            ColumnLayout {
                id: body
                width: parent.width
                spacing: 12
                Caption { text: "Detected Steam libraries"; font.weight: Font.Bold }
                Repeater {
                    model: win.bridge.libraries
                    Label {
                        required property string modelData
                        Layout.fillWidth: true
                        wrapMode: Text.WrapAnywhere
                        text: modelData
                        textFormat: Text.PlainText
                    }
                }
                Caption { visible: !win.bridge.libraries.length; text: "No Steam libraries detected." }
                Rule {}
                Caption { text: "Additional folders"; font.weight: Font.Bold }
                Repeater {
                    model: win.bridge.extras
                    RowLayout {
                        required property string modelData
                        id: entry
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true; text: entry.modelData
                            textFormat: Text.PlainText; wrapMode: Text.WrapAnywhere
                        }
                        ActionButton { text: "Remove"; onClicked: win.bridge.removeFolder(entry.modelData) }
                    }
                }
                ActionButton { text: "Add folder"; icon.name: "folder-add"; onClicked: picker.open() }
                Repeater {
                    model: win.bridge.warnings
                    Caption {
                        required property string modelData
                        Layout.fillWidth: true; color: "#ebc48f"; text: modelData; wrapMode: Text.WrapAnywhere
                    }
                }
            }
        }
    }
    Connections {
        target: win.bridge
        function onMessage(text, error) {
            notice.text = text
            notice.color = error ? "#ffc485" : "#7be1b8"
            toast.open()
            dismiss.restart()
        }
    }
    Popup {
        id: toast
        x: (win.width - width) / 2
        y: win.contentItem.height - height - 20
        padding: 16
        width: Math.min(540, notice.implicitWidth + 32)
        background: Rectangle { color: "#24262f"; border.color: win.line; radius: 10 }
        contentItem: Label { id: notice; textFormat: Text.PlainText; wrapMode: Text.Wrap }
        Timer { id: dismiss; interval: 5000; onTriggered: toast.close() }
    }
}
