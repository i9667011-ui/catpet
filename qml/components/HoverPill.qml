import QtQuick
import "."

// Compact two-action pill that fades in when the cursor lingers near the cat.
Item {
    id: root
    property color accent: Theme.rustHot
    signal sayClicked()
    signal menuClicked()

    width: 141
    height: 41

    function containsPoint(px, py) {
        return px >= -8 && px <= width + 8 && py >= -8 && py <= height + 8;
    }

    Rectangle {
        x: 4
        y: 4
        width: capsule.width
        height: capsule.height
        radius: height / 2
        color: Theme.shadow
    }

    Rectangle {
        id: capsule
        width: 138
        height: 38
        radius: height / 2
        color: Theme.cream
        border.width: 3
        border.color: Theme.ink

        Row {
            anchors.fill: parent
            anchors.leftMargin: 3
            anchors.rightMargin: 3
            spacing: 0

            // ---- Say ----
            Item {
                width: 58
                height: parent.height

                Rectangle {
                    anchors.fill: parent
                    anchors.topMargin: 3
                    anchors.bottomMargin: 3
                    radius: height / 2
                    color: sayArea.containsMouse ? Theme.withAlpha(root.accent, 0.38) : "transparent"
                }
                Row {
                    anchors.centerIn: parent
                    spacing: 5
                    Item {
                        width: 15
                        height: 15
                        anchors.verticalCenter: parent.verticalCenter
                        Rectangle { x: 0; y: 1; width: 15; height: 11; radius: 3.5; color: Theme.ink }
                        Rectangle { x: 3; y: 9; width: 4.6; height: 4.6; rotation: 45; color: Theme.ink }
                        Rectangle { x: 3; y: 3.6; width: 9; height: 1.8; radius: 0.9; color: Theme.creamHi }
                        Rectangle { x: 3; y: 6.6; width: 6; height: 1.8; radius: 0.9; color: Theme.creamHi }
                    }
                    Text {
                        text: "Say"
                        font.family: Theme.mono
                        font.bold: true
                        font.pixelSize: 11
                        color: Theme.ink
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                MouseArea {
                    id: sayArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.sayClicked()
                }
            }

            Rectangle {
                width: 2
                height: 20
                anchors.verticalCenter: parent.verticalCenter
                color: Theme.ink
                opacity: 0.55
            }

            // ---- Menu ----
            Item {
                width: 71
                height: parent.height

                Rectangle {
                    anchors.fill: parent
                    anchors.topMargin: 3
                    anchors.bottomMargin: 3
                    radius: height / 2
                    color: menuArea.containsMouse ? Theme.withAlpha(root.accent, 0.38) : "transparent"
                }
                Row {
                    anchors.centerIn: parent
                    spacing: 6
                    Item {
                        width: 14
                        height: 13
                        anchors.verticalCenter: parent.verticalCenter
                        Rectangle { x: 0; y: 0; width: 14; height: 2.4; radius: 1.2; color: Theme.ink }
                        Rectangle { x: 0; y: 5.3; width: 10; height: 2.4; radius: 1.2; color: Theme.ink }
                        Rectangle { x: 0; y: 10.6; width: 14; height: 2.4; radius: 1.2; color: Theme.ink }
                    }
                    Text {
                        text: "Menu"
                        font.family: Theme.mono
                        font.bold: true
                        font.pixelSize: 11
                        color: Theme.ink
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                MouseArea {
                    id: menuArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.menuClicked()
                }
            }
        }
    }
}
