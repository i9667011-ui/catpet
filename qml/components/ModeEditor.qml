import QtQuick
import QtQuick.Layouts
import "."

// Full modal editor for ~/.config/catpet/modes.json: pick a mode, edit its text, accent and
// base animation rhythm, or create a new one. Validation errors come straight from CoreConfig.
Item {
    id: root
    property bool opened: false
    property string initialModeId: ""
    signal closeRequested()

    // form state (field texts live in the controls; these mirror the non-text parts)
    property string originalId: ""
    property bool isNew: true
    property bool isBuiltin: false
    property color formAccent: "#c2a571"
    property var fAnim: ({})
    property string fPreset: ""
    property string errorText: ""
    property string flashText: ""
    property bool dirty: false
    property bool loading: false

    readonly property var presetList: {
        var out = [];
        var ms = engine.modes;
        for (var i = 0; i < ms.length; ++i) {
            if (ms[i].builtin)
                out.push({ id: ms[i].id, name: String(ms[i].name).split("/")[0].trim(), accent_color: ms[i].accent_color });
        }
        return out;
    }

    visible: opacity > 0.01
    opacity: opened ? 1.0 : 0.0
    Behavior on opacity { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

    onOpenedChanged: {
        if (opened) {
            loadMode(initialModeId);
            bridge.requestKeyboard();
            root.forceActiveFocus();
        }
    }
    Keys.onPressed: function (event) {
        if (!root.opened)
            return;
        if (event.key === Qt.Key_Escape) {
            root.closeRequested();
            event.accepted = true;
        } else if ((event.modifiers & Qt.ControlModifier) && (event.key === Qt.Key_S || event.key === Qt.Key_Return || event.key === Qt.Key_Enter)) {
            root.save();
            event.accepted = true;
        }
    }

    Timer {
        id: flashTimer
        interval: 2600
        onTriggered: root.flashText = ""
    }

    function markDirty() {
        if (!loading)
            dirty = true;
    }

    function loadMode(id) {
        loading = true;
        var m = config.modeForEditor(id || "");
        originalId = m.id || "";
        isNew = originalId === "";
        isBuiltin = m.builtin === true;
        nameField.text = m.name || "";
        idField.text = m.id || "";
        accentField.text = (m.accent_color || "#c2a571").toLowerCase();
        descField.text = m.description || "";
        var ph = m.phrases || {};
        tStart.text = ph.on_start || "";
        tClick.text = ph.on_click || "";
        tSwitch.text = ph.on_mode_switch || "";
        tCheck.text = ph.idle_check_in || "";
        tPrompt.text = ph.on_prompt || "";
        formAccent = accentField.text;
        fAnim = m.animation_state || ({});
        fPreset = m.animation_preset || "";
        errorText = "";
        flashText = "";
        dirty = false;
        loading = false;
        Qt.callLater(function() {
            nameField.inputItem.cursorPosition = 0;
            idField.inputItem.cursorPosition = 0;
            accentField.inputItem.cursorPosition = 0;
            descField.inputItem.cursorPosition = 0;
        });
    }

    function startNew() {
        loadMode("");
        nameField.inputItem.forceActiveFocus();
    }

    function selectFromList(id) {
        if (id === originalId && !isNew)
            return;
        loadMode(id);
    }

    function applyPreset(id) {
        if (fPreset === id && fAnim && Object.keys(fAnim).length > 0)
            return;
        fAnim = config.animationPreset(id);
        fPreset = id;
        markDirty();
    }

    function normalizeAccent() {
        var t = accentField.text.trim().toLowerCase();
        if (/^[0-9a-f]{6}$/.test(t))
            t = "#" + t;
        accentField.text = t;
        formAccent = t;
    }

    function splitLines(s) {
        var out = [];
        var parts = String(s).split("\n");
        for (var i = 0; i < parts.length; ++i) {
            var p = parts[i].trim();
            if (p.length > 0)
                out.push(p);
        }
        return out;
    }

    function currentPayload() {
        return {
            id: idField.text.trim().toLowerCase(),
            name: nameField.text.trim(),
            description: descField.text.trim(),
            accent_color: accentField.text.trim().toLowerCase(),
            animation_state: fAnim,
            phrases: {
                on_start: splitLines(tStart.text),
                on_click: splitLines(tClick.text),
                on_mode_switch: splitLines(tSwitch.text),
                idle_check_in: splitLines(tCheck.text),
                on_prompt: splitLines(tPrompt.text)
            }
        };
    }

    function save() {
        errorText = "";
        flashText = "";
        normalizeAccent();
        var res = config.saveModeFromEditor(currentPayload(), originalId);
        if (!res.ok) {
            errorText = res.error || "Could not save this mode.";
            return;
        }
        loadMode(res.id);
        flashText = "Saved. The overlay picked up your changes.";
        flashTimer.restart();
        bridge.requestKeyboard();
    }

    function remove() {
        errorText = "";
        flashText = "";
        if (isNew || originalId === "") {
            loadMode("");
            return;
        }
        var res = config.deleteModeFromEditor(originalId);
        if (!res.ok) {
            errorText = res.error || "Could not delete this mode.";
            return;
        }
        var ms = engine.modes;
        if (ms.length > 0)
            loadMode(ms[0].id);
        else
            loadMode("");
        flashText = "Mode deleted.";
        flashTimer.restart();
    }

    function defaultHint() {
        if (errorText !== "")
            return "";
        if (isNew)
            return "NEW MODE · one line per entry · bullets are optional";
        if (isBuiltin)
            return "BUILT-IN · editable, cannot be deleted";
        return "CUSTOM MODE · edits apply as soon as you save";
    }

    // ---------------------------------------------------------------- scrim
    Rectangle {
        anchors.fill: parent
        color: Theme.scrim
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        onWheel: function (wheel) { wheel.accepted = true; }
    }

    // ---------------------------------------------------------------- panel
    Rectangle {
        x: panel.x + 6
        y: panel.y + 6
        width: panel.width
        height: panel.height
        radius: 10
        color: Theme.shadow
    }

    Rectangle {
        id: panel
        x: 16
        y: 14
        width: 628
        height: 622
        radius: 10
        color: Theme.cream
        border.width: 4
        border.color: Theme.ink

        // ---------- header ----------
        Rectangle {
            x: 14
            y: 11
            width: 8
            height: 24
            radius: 2
            color: Theme.rustHot
            border.width: 1.5
            border.color: Theme.ink
        }
        Row {
            x: 30
            y: 8
            spacing: 10

            Text {
                id: titleText
                text: "Mode Editor"
                font.family: Theme.display
                font.bold: true
                font.italic: true
                font.pixelSize: 25
                color: Theme.ink
            }
            Text {
                text: "modes.json"
                font.family: Theme.mono
                font.bold: true
                font.pixelSize: 10
                color: Theme.taupe
                anchors.baseline: titleText.baseline
            }
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 14
            y: 17
            text: "Esc close  ·  Ctrl+S save"
            font.family: Theme.mono
            font.pixelSize: 9
            color: Theme.slate
        }
        Rectangle {
            x: 14
            y: 42
            width: panel.width - 28
            height: 2
            color: Theme.ink
            opacity: 0.8
        }

        // ---------- left: mode list ----------
        Item {
            id: leftCol
            x: 14
            y: 50
            width: 150
            height: 512

            Rectangle {
                id: listFrame
                width: parent.width
                height: parent.height - 40
                radius: 5
                color: Theme.creamHi
                border.width: 2
                border.color: Theme.ink

                ListView {
                    id: modeList
                    anchors.fill: parent
                    anchors.margins: 4
                    clip: true
                    spacing: 3
                    boundsBehavior: Flickable.StopAtBounds
                    model: engine.modes

                    delegate: Rectangle {
                        id: rowItem
                        width: modeList.width
                        height: 38
                        radius: 4
                        property bool sel: root.originalId !== "" && modelData.id === root.originalId
                        color: sel ? Theme.ink : (rowArea.containsMouse ? Theme.creamLight : "transparent")

                        Rectangle {
                            x: 6
                            y: 8
                            width: 5
                            height: 22
                            radius: 2.5
                            color: modelData.accent_color
                            border.width: 1
                            border.color: rowItem.sel ? Theme.creamHi : Theme.ink
                        }
                        Column {
                            x: 17
                            width: rowItem.width - 17 - 26
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: 0

                            Text {
                                width: parent.width
                                text: modelData.name
                                elide: Text.ElideRight
                                font.family: Theme.body
                                font.bold: true
                                font.pixelSize: 12
                                color: rowItem.sel ? Theme.creamLight : Theme.ink
                            }
                            Text {
                                width: parent.width
                                text: modelData.builtin ? "built-in" : "custom"
                                elide: Text.ElideRight
                                font.family: Theme.mono
                                font.pixelSize: 8
                                color: rowItem.sel ? Theme.sand2 : Theme.taupe
                            }
                        }
                        MouseArea {
                            id: rowArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.selectFromList(modelData.id)
                        }
                    }
                }
            }

            InkButton {
                y: parent.height - 34
                width: parent.width
                height: 34
                text: "+ New mode"
                tone: "paper"
                fontSize: 12
                onClicked: root.startNew()
            }
        }

        // ---------- right: form ----------
        ColumnLayout {
            id: form
            x: 176
            y: 50
            width: 438
            height: 512
            spacing: 6

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                InkField {
                    id: nameField
                    Layout.fillWidth: true
                    label: "Name"
                    placeholder: "e.g. Studio Gremlin"
                    onEdited: root.markDirty()
                }
                InkField {
                    id: idField
                    Layout.preferredWidth: 116
                    label: "Id (slug)"
                    mono: true
                    placeholder: "studio-gremlin"
                    onEdited: root.markDirty()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                InkField {
                    id: accentField
                    Layout.preferredWidth: 104
                    label: "Accent hex"
                    mono: true
                    placeholder: "#d94e38"
                    onEdited: {
                        root.formAccent = text.trim().toLowerCase();
                        root.markDirty();
                    }
                    onEditingFinished: {
                        root.normalizeAccent();
                        root.markDirty();
                    }
                }

                // quick palette swatches
                Item {
                    Layout.preferredWidth: 84
                    Layout.preferredHeight: 49

                    Text {
                        id: swLabel
                        anchors.left: parent.left
                        anchors.top: parent.top
                        text: "SWATCHES"
                        font.family: Theme.mono
                        font.bold: true
                        font.pixelSize: 10
                        font.letterSpacing: 1.3
                        color: Theme.sand
                    }
                    Grid {
                        anchors.left: parent.left
                        anchors.top: swLabel.bottom
                        anchors.topMargin: 6
                        columns: 4
                        spacing: 4

                        Repeater {
                            model: Theme.swatches
                            delegate: Rectangle {
                                width: 17
                                height: 17
                                radius: 3
                                color: modelData
                                border.width: 1.5
                                border.color: Theme.ink
                                opacity: swArea.containsMouse ? 1.0 : 0.95
                                MouseArea {
                                    id: swArea
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        accentField.text = modelData;
                                        root.formAccent = modelData;
                                        root.markDirty();
                                    }
                                }
                            }
                        }
                    }
                }

                // base animation rhythm
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 49

                    Text {
                        id: preLabel
                        anchors.left: parent.left
                        anchors.top: parent.top
                        text: "ANIMATION"
                        font.family: Theme.mono
                        font.bold: true
                        font.pixelSize: 10
                        font.letterSpacing: 1.3
                        color: Theme.sand
                    }
                    Row {
                        anchors.left: parent.left
                        anchors.top: preLabel.bottom
                        anchors.topMargin: 6
                        spacing: 5

                        Repeater {
                            model: root.presetList
                            InkButton {
                                text: modelData.name
                                tone: "chip"
                                selected: root.fPreset === modelData.id
                                fontSize: 9
                                padH: 7
                                minHeight: 24
                                onClicked: root.applyPreset(modelData.id)
                            }
                        }
                    }
                }
            }

            InkField {
                id: descField
                Layout.fillWidth: true
                label: "Description"
                placeholder: "One line describing what this mode is for"
                onEdited: root.markDirty()
            }

            InkTextArea {
                id: tStart
                Layout.fillWidth: true
                label: "ON_START"
                hint: "greeting when CatPet launches"
                placeholder: "One line per entry…"
                areaHeight: 46
                onTextChanged: root.markDirty()
            }
            InkTextArea {
                id: tClick
                Layout.fillWidth: true
                label: "ON_CLICK"
                hint: "poked cat / Say button"
                placeholder: "One line per entry…"
                areaHeight: 46
                onTextChanged: root.markDirty()
            }
            InkTextArea {
                id: tSwitch
                Layout.fillWidth: true
                label: "ON_MODE_SWITCH"
                hint: "when this mode turns on"
                placeholder: "One line per entry…"
                areaHeight: 46
                onTextChanged: root.markDirty()
            }
            InkTextArea {
                id: tCheck
                Layout.fillWidth: true
                label: "IDLE_CHECK_IN"
                hint: "periodic nudge"
                placeholder: "One line per entry…"
                areaHeight: 46
                onTextChanged: root.markDirty()
            }
            InkTextArea {
                id: tPrompt
                Layout.fillWidth: true
                label: "ON_PROMPT"
                hint: "Prompt me button"
                placeholder: "One line per entry…"
                areaHeight: 46
                onTextChanged: root.markDirty()
            }
        }

        // ---------- footer ----------
        Rectangle {
            x: 14
            y: panel.height - 50
            width: panel.width - 28
            height: 2
            color: Theme.ink
            opacity: 0.25
        }

        Text {
            id: statusText
            x: 14
            anchors.verticalCenter: footerRow.verticalCenter
            width: footerRow.x - 14 - 10
            elide: Text.ElideRight
            text: root.errorText !== "" ? root.errorText : (root.flashText !== "" ? root.flashText : root.defaultHint())
            color: root.errorText !== "" ? Theme.rustHot : (root.flashText !== "" ? Theme.ink : Theme.taupe)
            font.family: root.errorText !== "" ? Theme.body : Theme.mono
            font.bold: root.errorText !== ""
            font.pixelSize: root.errorText !== "" ? 12 : 9.5
        }

        Row {
            id: footerRow
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 10
            spacing: 7

            InkButton {
                visible: !root.isBuiltin
                enabled: !root.isNew
                text: "Delete"
                tone: "danger"
                fontSize: 12
                minHeight: 32
                onClicked: root.remove()
            }
            InkButton {
                text: "Close"
                tone: "paper"
                fontSize: 12
                minHeight: 32
                onClicked: root.closeRequested()
            }
            InkButton {
                text: "Save mode"
                tone: "primary"
                accent: root.formAccent
                fontSize: 12
                minHeight: 32
                onClicked: root.save()
            }
        }
    }
}
