import QtQuick
import "."

// Single-line inked input. `text` is an alias to the inner TextInput.
Item {
    id: root
    property alias text: input.text
    property alias inputItem: input
    property string label: ""
    property string placeholder: ""
    property bool mono: false
    property bool readOnly: false
    property int fontSize: 13
    property int fieldHeight: 34
    property int labelSize: 10
    property int maxLength: 120
    signal edited()
    signal editingFinished()

    implicitHeight: (label !== "" ? labelSize + 5 : 0) + fieldHeight
    implicitWidth: 160

    Text {
        id: lab
        visible: root.label !== ""
        text: root.label.toUpperCase()
        anchors.left: parent.left
        anchors.top: parent.top
        font.family: Theme.mono
        font.pixelSize: root.labelSize
        font.bold: true
        font.letterSpacing: 1.3
        color: Theme.sand
    }

    Rectangle {
        id: box
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: lab.bottom
        anchors.topMargin: lab.visible ? 5 : 0
        height: root.fieldHeight
        radius: 4
        color: root.readOnly ? "#e6d8b9" : Theme.creamLight
        border.width: input.activeFocus ? 3 : 2
        border.color: input.activeFocus ? Theme.rustHot : Theme.ink

        TextInput {
            id: input
            anchors.fill: parent
            anchors.leftMargin: 9
            anchors.rightMargin: 9
            verticalAlignment: TextInput.AlignVCenter
            color: root.readOnly ? Theme.taupe : Theme.ink
            font.family: root.mono ? Theme.mono : Theme.body
            font.pixelSize: root.fontSize
            font.bold: true
            selectByMouse: true
            readOnly: root.readOnly
            maximumLength: root.maxLength
            clip: true
            selectionColor: Theme.rustHot
            selectedTextColor: Theme.creamLight
            onActiveFocusChanged: {
                if (activeFocus && !root.readOnly)
                    bridge.requestKeyboard();
            }
            onTextEdited: root.edited()
            onEditingFinished: root.editingFinished()
            onTextChanged: {
                if (!activeFocus && cursorPosition !== 0) {
                    Qt.callLater(function() {
                        if (!input.activeFocus && input.cursorPosition !== 0)
                            input.cursorPosition = 0;
                    });
                }
            }

            Text {
                visible: input.text.length === 0 && !root.readOnly
                text: root.placeholder
                color: Theme.taupe
                font.family: input.font.family
                font.pixelSize: input.font.pixelSize
                font.bold: false
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    MouseArea {
        anchors.fill: box
        z: -1
        onClicked: {
            if (!root.readOnly)
                input.forceActiveFocus();
        }
    }
}
