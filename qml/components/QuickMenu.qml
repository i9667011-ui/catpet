import QtQuick
import "."

// Right-click / pill menu: mode picker, quick actions, toggles and check-in cadence.
Item {
    id: root
    property bool opened: false
    property var modesModel: []
    property string activeModeId: ""
    property bool muted: false
    property int checkInMinutes: 0
    property bool alwaysOnTop: true
    property bool hoverPill: true
    property bool standing: false
    property bool running: true
    property color accent: Theme.rustHot

    signal modeSelected(string id)
    signal sayRequested()
    signal remindRequested()
    signal editRequested()
    signal muteToggled()
    signal standToggled()
    signal runToggled()
    signal checkInSet(int minutes)
    signal pinToggled()
    signal hoverToggled()
    signal hideRequested()
    signal quitRequested()

    readonly property var checkInOptions: [
        { label: "Off", value: 0 },
        { label: "15m", value: 15 },
        { label: "30m", value: 30 },
        { label: "60m", value: 60 }
    ]

    width: 306
    height: panel.height + 6
    opacity: opened ? 1.0 : 0.0
    visible: opened || opacity > 0.01
    scale: opened ? 1.0 : 0.95
    transformOrigin: Item.TopRight

    Behavior on opacity { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
    Behavior on scale { NumberAnimation { duration: 200; easing.type: Easing.OutBack; easing.overshoot: 1.5 } }

    Rectangle {
        x: 5
        y: 5
        width: panel.width
        height: panel.height
        radius: 9
        color: Theme.shadow
    }

    Rectangle {
        id: panel
        width: root.width - 5
        height: col.implicitHeight + 22
        radius: 9
        color: Theme.cream
        border.width: 4
        border.color: Theme.ink

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onPressed: function(mouse) { mouse.accepted = true; }
        }

        Column {
            id: col
            x: 12
            y: 11
            width: panel.width - 24
            spacing: 7

            // ---------- header ----------
            Item {
                width: parent.width
                height: 22

                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    Rectangle {
                        width: 9
                        height: 9
                        rotation: 45
                        color: root.accent
                        border.width: 1.5
                        border.color: Theme.ink
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: "CATPET"
                        font.family: Theme.mono
                        font.bold: true
                        font.pixelSize: 12
                        font.letterSpacing: 2.4
                        color: Theme.ink
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                Text {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: "ESC"
                    font.family: Theme.mono
                    font.bold: true
                    font.pixelSize: 9
                    font.letterSpacing: 1.4
                    color: Theme.taupe
                }
            }

            // ---------- modes ----------
            Column {
                width: parent.width
                spacing: 3

                Repeater {
                    model: root.modesModel

                    delegate: Rectangle {
                        id: row
                        width: parent.width
                        height: 35
                        radius: 5
                        property bool on: modelData.id === root.activeModeId
                        color: on ? Theme.ink : (rowArea.containsMouse ? Theme.creamLight : "transparent")
                        border.width: on ? 0 : (rowArea.containsMouse ? 2 : 0)
                        border.color: Theme.ink

                        Rectangle {
                            x: 8
                            y: 6
                            width: 7
                            height: 23
                            radius: 3.5
                            color: modelData.accent_color
                            border.width: 1.5
                            border.color: row.on ? Theme.creamHi : Theme.ink
                        }

                        Column {
                            x: 24
                            width: row.width - 24 - 40
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 0

                            Text {
                                width: parent.width
                                text: modelData.name
                                elide: Text.ElideRight
                                font.family: Theme.body
                                font.bold: true
                                font.pixelSize: 14
                                color: row.on ? Theme.creamLight : Theme.ink
                            }
                            Text {
                                width: parent.width
                                text: modelData.description
                                elide: Text.ElideRight
                                font.family: Theme.body
                                font.pixelSize: 10
                                color: row.on ? Theme.sand2 : Theme.taupe
                            }
                        }

                        Text {
                            visible: row.on
                            anchors.right: parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            text: "ON"
                            font.family: Theme.mono
                            font.bold: true
                            font.pixelSize: 9
                            font.letterSpacing: 1.2
                            color: root.accent
                        }

                        MouseArea {
                            id: rowArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.modeSelected(modelData.id)
                        }
                    }
                }
            }

            // ---------- divider ----------
            Rectangle {
                width: parent.width
                height: 2
                color: Theme.ink
                opacity: 0.85
            }

            // ---------- actions ----------
            Row {
                width: parent.width
                spacing: 6

                InkButton {
                    width: (col.width - 12) / 3
                    text: "Say"
                    tone: "primary"
                    accent: root.accent
                    fontSize: 12
                    onClicked: root.sayRequested()
                }
                InkButton {
                    width: (col.width - 12) / 3
                    text: "Remind…"
                    tone: "paper"
                    fontSize: 12
                    onClicked: root.remindRequested()
                }
                InkButton {
                    width: (col.width - 12) / 3
                    text: "+ Quotes"
                    tone: "paper"
                    fontSize: 12
                    onClicked: root.editRequested()
                }
            }

            // ---------- toggles ----------
            Row {
                width: parent.width
                spacing: 4

                InkButton {
                    width: (col.width - 16) / 5
                    text: root.standing ? "2 Legs" : "4 Legs"
                    tone: "chip"
                    selected: root.standing
                    fontSize: 9
                    padH: 3
                    onClicked: root.standToggled()
                }
                InkButton {
                    width: (col.width - 16) / 5
                    text: root.running ? "Stay" : "Roam"
                    tone: "chip"
                    selected: !root.running
                    fontSize: 9
                    padH: 3
                    onClicked: root.runToggled()
                }
                InkButton {
                    width: (col.width - 16) / 5
                    text: root.muted ? "Muted" : "Mute"
                    tone: "chip"
                    selected: root.muted
                    fontSize: 9
                    padH: 3
                    onClicked: root.muteToggled()
                }
                InkButton {
                    width: (col.width - 16) / 5
                    text: root.alwaysOnTop ? "Top" : "Back"
                    tone: "chip"
                    selected: root.alwaysOnTop
                    fontSize: 9
                    padH: 3
                    onClicked: root.pinToggled()
                }
                InkButton {
                    width: (col.width - 16) / 5
                    text: "Pill"
                    tone: "chip"
                    selected: root.hoverPill
                    fontSize: 9
                    padH: 3
                    onClicked: root.hoverToggled()
                }
            }

            // ---------- check-ins ----------
            Row {
                width: parent.width
                spacing: 5

                Text {
                    text: "CHECK-INS"
                    font.family: Theme.mono
                    font.bold: true
                    font.pixelSize: 9
                    font.letterSpacing: 1.1
                    color: Theme.slate
                    anchors.verticalCenter: parent.verticalCenter
                }
                Repeater {
                    model: root.checkInOptions

                    InkButton {
                        text: modelData.label
                        tone: "chip"
                        selected: root.checkInMinutes === modelData.value
                        fontSize: 10
                        padH: 8
                        minHeight: 24
                        onClicked: root.checkInSet(modelData.value)
                    }
                }
            }

            // ---------- footer ----------
            Item {
                width: parent.width
                height: 30

                InkButton {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Hide cat"
                    tone: "ghost"
                    fontSize: 11
                    minHeight: 28
                    onClicked: root.hideRequested()
                }
                InkButton {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Turn Off"
                    tone: "danger"
                    fontSize: 11
                    minHeight: 28
                    onClicked: root.quitRequested()
                }
                Text {
                    anchors.centerIn: parent
                    text: "right-click toggles"
                    font.family: Theme.mono
                    font.pixelSize: 8
                    color: Theme.taupe
                }
            }
        }
    }
}
