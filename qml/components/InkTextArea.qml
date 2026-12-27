import QtQuick
import "."

// Multi-line inked text box. Lines are entered one per line; the inner TextEdit scrolls when
// tall content is focused.
Rectangle {
    id: root
    property alias text: edit.text
    property alias editItem: edit
    property alias label: lab.text
    property string hint: ""
    property string placeholder: ""
    property alias countText: countLabel.text
    property int areaHeight: 48

    radius: 4
    color: edit.activeFocus ? Theme.creamLight : "#f3e7cb"
    border.width: edit.activeFocus ? 3 : 2
    border.color: edit.activeFocus ? Theme.rustHot : Theme.ink
    implicitHeight: 16 + areaHeight

    Text {
        id: lab
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.top: parent.top
        anchors.topMargin: 3
        font.family: Theme.mono
        font.pixelSize: 9
        font.bold: true
        font.letterSpacing: 1.2
        color: Theme.slate
    }
    Text {
        id: hintLabel
        anchors.right: countLabel.left
        anchors.rightMargin: 8
        anchors.top: parent.top
        anchors.topMargin: 3
        text: root.hint
        font.family: Theme.body
        font.pixelSize: 9
        color: Theme.taupe
    }
    Text {
        id: countLabel
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.top: parent.top
        anchors.topMargin: 3
        font.family: Theme.mono
        font.pixelSize: 9
        font.bold: true
        color: Theme.rust
    }

    Flickable {
        id: flick
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: lab.bottom
        anchors.topMargin: 2
        anchors.bottom: parent.bottom
        clip: true
        interactive: false
        contentWidth: width
        contentHeight: edit.contentHeight + 8
        boundsBehavior: Flickable.StopAtBounds

        TextEdit {
            id: edit
            x: 8
            y: 2
            width: flick.width - 16
            wrapMode: TextEdit.Wrap
            selectByMouse: true
            color: Theme.ink
            font.family: Theme.body
            font.pixelSize: 12
            selectionColor: Theme.rustHot
            selectedTextColor: Theme.creamLight
            onActiveFocusChanged: if (activeFocus) bridge.requestKeyboard()
            onTextChanged: {
                root.countText = root.lineCount();
                if (!activeFocus && cursorPosition !== 0) cursorPosition = 0;
                if (activeFocus)
                    flick.contentY = Math.max(0, Math.min(edit.cursorRectangle.y - flick.height + 30, flick.contentHeight - flick.height));
            }
            onCursorRectangleChanged: if (activeFocus) flick.contentY = Math.max(0, Math.min(cursorRectangle.y - flick.height + 30, flick.contentHeight - flick.height))

            Text {
                visible: edit.text.length === 0
                text: root.placeholder
                color: Theme.taupe
                font.family: edit.font.family
                font.pixelSize: edit.font.pixelSize
                x: 1
                y: 1
            }
        }
    }

    function lineCount() {
        var t = edit.text;
        if (t.length === 0)
            return 0;
        var n = 0;
        var parts = t.split("\n");
        for (var i = 0; i < parts.length; ++i)
            if (parts[i].trim().length > 0)
                n++;
        return n;
    }
    function refreshCount() { countText = lineCount(); }
    Component.onCompleted: refreshCount()
}
