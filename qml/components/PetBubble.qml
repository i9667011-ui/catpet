import QtQuick
import "."

// Parchment speech bubble: bold ink frame, hard offset shadow, accent strip, typewriter text,
// block caret, and a vector tail that aims back at the cat.
Item {
    id: root
    property string fullText: ""
    property string shownText: ""
    property string speaker: ""
    property color accent: Theme.rustHot
    property bool typing: false
    property bool active: false
    property int serial: 0
    property real tailShift: -16
    property bool caretOn: true

    readonly property real maxTextWidth: 486
    readonly property real minTextWidth: 170
    readonly property alias bodyWidth: body.width
    readonly property alias bodyHeight: body.height
    readonly property real textW: Math.max(minTextWidth, Math.min(maxTextWidth, Math.ceil(tm.advanceWidth) + 4))
    readonly property real tailCx: Math.round(Math.max(34, Math.min(body.width - 34, body.width / 2 + tailShift)))

    width: body.width
    height: body.height + 26
    opacity: active ? 1.0 : 0.0
    visible: opacity > 0.015

    Behavior on opacity { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

    TextMetrics {
        id: tm
        font.family: Theme.body
        font.pixelSize: 18
        font.bold: true
        text: root.fullText.length ? root.fullText : " "
    }

    Timer {
        interval: 420
        repeat: true
        running: root.typing && root.visible
        onTriggered: root.caretOn = !root.caretOn
        onRunningChanged: if (running) root.caretOn = true
    }
    onTypingChanged: caretOn = true
    onSerialChanged: {
        if (root.active) {
            pulse.scale = 0.93;
            serialPop.restart();
        }
    }

    function esc(s) {
        return s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
    }
    function hexColor(c) {
        function h(v) { var s = Math.round(v * 255).toString(16); return s.length < 2 ? "0" + s : s; }
        return "#" + h(c.r) + h(c.g) + h(c.b);
    }

    Item {
        id: pop
        width: root.width
        height: root.height
        transformOrigin: Item.Bottom
        scale: root.active ? 1.0 : 0.86
        Behavior on scale { NumberAnimation { duration: 360; easing.type: Easing.OutBack; easing.overshoot: 1.8 } }

        Item {
            id: pulse
            width: root.width
            height: root.height
            transformOrigin: Item.Bottom

            SequentialAnimation {
                id: serialPop
                NumberAnimation { target: pulse; property: "scale"; to: 0.95; duration: 70; easing.type: Easing.OutQuad }
                NumberAnimation { target: pulse; property: "scale"; to: 1.0; duration: 380; easing.type: Easing.OutBack; easing.overshoot: 2.6 }
            }

            // hard offset shadow
            Rectangle {
                x: 5
                y: 5
                width: body.width
                height: body.height
                radius: 8
                color: Theme.shadow
            }

            // tail (canvas triangle: cream fill + two inked sides)
            Canvas {
                id: tailCanvas
                x: root.tailCx - 22
                y: body.height - 6
                width: 44
                height: 30
                renderTarget: Canvas.FramebufferObject
                onPaint: {
                    var ctx = getContext("2d");
                    ctx.clearRect(0, 0, width, height);
                    ctx.lineJoin = "round";
                    ctx.lineCap = "round";
                    // fill
                    ctx.beginPath();
                    ctx.moveTo(6, 6);
                    ctx.lineTo(22, 26);
                    ctx.lineTo(38, 6);
                    ctx.closePath();
                    ctx.fillStyle = "#EAD6B3";
                    ctx.fill();
                    // inked sides (left open where it meets the bubble)
                    ctx.beginPath();
                    ctx.moveTo(6, 6);
                    ctx.lineTo(22, 26);
                    ctx.lineTo(38, 6);
                    ctx.strokeStyle = "#1c1b19";
                    ctx.lineWidth = 4;
                    ctx.stroke();
                }
                onXChanged: requestPaint()
            }

            // body
            Rectangle {
                id: body
                width: Math.max(264, 46 + root.textW + 10)
                height: col.implicitHeight + 24
                radius: 8
                color: Theme.cream
                border.width: 4
                border.color: Theme.ink

                // accent strip
                Rectangle {
                    x: 13
                    y: 11
                    width: 5
                    height: body.height - 22
                    radius: 2.5
                    color: root.accent
                    border.width: 1.5
                    border.color: Theme.ink
                }
                // warm paper highlight along the top edge
                Rectangle {
                    x: 26
                    y: 5
                    width: body.width - 52
                    height: 2.5
                    radius: 1.2
                    color: Theme.withAlpha(Theme.creamLight, 0.7)
                }

                Column {
                    id: col
                    x: 30
                    y: 11
                    width: body.width - 30 - 14
                    spacing: 4

                    Item {
                        width: parent.width
                        height: 15
                        Row {
                            spacing: 6
                            Rectangle {
                                width: 7
                                height: 7
                                color: root.accent
                                border.width: 1
                                border.color: Theme.ink
                                anchors.verticalCenter: parent.verticalCenter
                            }
                            Text {
                                text: "CATPET // " + root.speaker.toUpperCase()
                                font.family: Theme.mono
                                font.bold: true
                                font.pixelSize: 10
                                font.letterSpacing: 1.5
                                color: Theme.slate
                            }
                        }
                        Text {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: "///"
                            font.family: Theme.mono
                            font.bold: true
                            font.pixelSize: 11
                            color: Theme.taupe
                        }
                    }

                    // Text area: invisible full-text copy reserves final height so the bubble
                    // never jumps while lines are still being typed.
                    Item {
                        width: root.textW
                        height: measure.implicitHeight

                        Text {
                            id: measure
                            visible: false
                            width: root.textW
                            text: root.fullText.length ? root.fullText : " "
                            wrapMode: Text.Wrap
                            font.family: Theme.body
                            font.pixelSize: 18
                            font.bold: true
                            lineHeight: 1.06
                        }
                        Text {
                            width: parent.width
                            text: root.esc(root.shownText) + (root.typing
                                ? (root.caretOn
                                    ? "<font color=\"" + root.hexColor(root.accent) + "\">▌</font>"
                                    : "<font color=\"#00EAD6B3\">▌</font>")
                                : "")
                            textFormat: Text.StyledText
                            wrapMode: Text.Wrap
                            font.family: Theme.body
                            font.pixelSize: 18
                            font.bold: true
                            lineHeight: 1.06
                            color: Theme.ink
                        }
                    }
                }
            }

            // seam: hides the bubble border where the tail opens into it
            Rectangle {
                x: root.tailCx - 8.3
                y: body.height - 5
                width: 16.6
                height: 6.2
                color: Theme.cream
            }

            // click to dismiss
            MouseArea {
                x: 0
                y: 0
                width: body.width
                height: body.height
                cursorShape: Qt.PointingHandCursor
                onClicked: engine.dismissSpeech()
            }
        }
    }
}
