import QtQuick
import "."

// Inked, hard-shadowed button used across every CatPet control.
// tone: primary | dark | paper | ghost | danger | chip | link
Item {
    id: root
    property string text: ""
    property string tone: "primary"
    property bool selected: false
    property color accent: Theme.rustHot
    property int fontSize: 13
    property bool bold: true
    property bool mono: false
    property int padH: root.tone === "chip" ? 12 : 16
    property int minHeight: root.tone === "chip" ? 26 : 34
    default property alias extraContent: extra.data
    signal clicked()

    readonly property bool isChip: tone === "chip"
    readonly property bool flatTone: tone === "ghost" || tone === "link" || tone === "danger"
    readonly property color bgColor: {
        var hov = area.containsMouse;
        var down = area.pressed;
        switch (tone) {
        case "primary":
            return down ? Qt.darker(accent, 1.14) : (hov ? Qt.lighter(accent, 1.07) : accent);
        case "dark":
            return hov ? Theme.ink2 : Theme.ink;
        case "paper":
            return hov ? Theme.creamLight : Theme.cream;
        case "danger":
            return hov ? Theme.withAlpha(Theme.rustHot, 0.16) : "transparent";
        case "chip":
            return selected ? Theme.ink : (hov ? Theme.creamLight : Theme.creamHi);
        case "ghost":
            return hov ? Theme.withAlpha(Theme.ink, 0.10) : "transparent";
        case "link":
            return "transparent";
        default:
            return accent;
        }
    }
    readonly property color fgColor: {
        switch (tone) {
        case "primary": return Theme.textOn(accent);
        case "dark": return Theme.creamLight;
        case "danger": return Theme.rustHot;
        case "chip": return selected ? Theme.creamLight : Theme.ink;
        case "link": return Theme.rustHot;
        default: return Theme.ink;
        }
    }
    readonly property color borderColor: {
        switch (tone) {
        case "primary": return Theme.ink;
        case "dark": return Theme.inkDeep;
        case "chip": return selected ? Theme.inkDeep : Theme.ink;
        case "danger": return Theme.rustHot;
        case "link": return "transparent";
        default: return Theme.ink;
        }
    }
    readonly property int borderW: {
        switch (tone) {
        case "link": return 0;
        case "ghost": return 2;
        case "chip": return 2;
        default: return 3;
        }
    }

    implicitWidth: label.implicitWidth + padH * 2
    implicitHeight: Math.max(minHeight, label.implicitHeight + (isChip ? 8 : 14))
    width: implicitWidth
    height: implicitHeight
    opacity: enabled ? 1.0 : 0.42

    Rectangle {
        id: shadow
        visible: !root.flatTone
        x: (bg.x) + (root.isChip ? 2 : 3)
        y: (bg.y) + (root.isChip ? 2 : 3)
        width: root.width
        height: root.height
        radius: root.isChip ? height / 2 : 5
        color: Theme.shadow
        opacity: area.pressed ? 0.35 : 1.0
        Behavior on opacity { NumberAnimation { duration: 70 } }
    }

    Rectangle {
        id: bg
        x: (area.pressed && !root.flatTone) ? 2 : 0
        y: (area.pressed && !root.flatTone) ? 2 : 0
        width: root.width
        height: root.height
        radius: root.isChip ? height / 2 : 5
        color: root.bgColor
        border.width: root.borderW
        border.color: root.borderColor
        Behavior on color { ColorAnimation { duration: 90 } }

        Text {
            id: label
            anchors.centerIn: parent
            text: root.text
            color: root.fgColor
            font.family: root.mono ? Theme.mono : Theme.body
            font.pixelSize: root.fontSize
            font.bold: root.bold
            font.letterSpacing: root.mono ? 0.4 : 0.1
            elide: Text.ElideRight
        }
        Item {
            id: extra
            anchors.fill: parent
        }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
