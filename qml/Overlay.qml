import QtQuick
import QtQuick.Layouts
import CatPet 1.0
import "components"

// CatPet overlay root. The window is a transparent, click-through layer-shell surface; the
// only interactive pixels are the union of shapes reported to bridge.setHitShapes().
Item {
    id: root
    objectName: "overlayRoot"
    width: 660
    height: 650

    property bool menuOpen: false
    property bool editorOpen: false
    property bool remindOpen: false
    property bool autoRun: true
    property real catScale: 0.17
    property real menuX: 340
    property real menuY: 160
    property string editorModeId: ""
    property int maskCalls: 0

    // Roaming state across the entire screen
    property bool roamMoving: true
    property real roamPosX: 0
    property real roamPosY: 0
    property real roamTargetX: 0
    property real roamTargetY: 0
    property bool roamInit: false
    property string roamAppName: ""
    property int roamWaitTicks: 0
    property real roamSpeed: 2.8

    // User reminder state
    property string pendingReminderText: ""
    property int remindMinutes: 5

    readonly property bool isRunningNow: autoRun && roamMoving && !menuOpen && !editorOpen && !remindOpen && !bridge.dragging && !pillVisible

    // ---------------------------------------------------------------- the cat
    CatRig {
        id: cat
        objectName: "cat"
        x: 279
        y: 480
        width: 600
        height: 520
        transform: Scale {
            xScale: root.catScale
            yScale: root.catScale
        }
        active: engine.visible
        animationState: engine.activeAnimation
        accentColor: engine.accentColor
        mouthOpen: engine.mouthOpen
        runSpeed: root.isRunningNow ? 1.0 : 0.0
        gazeX: bridge.pointerValid ? Math.max(-1, Math.min(1, (bridge.pointerX - (cat.x + 270 * root.catScale)) / (300 * root.catScale))) : 0
        gazeY: bridge.pointerValid ? Math.max(-1, Math.min(1, (bridge.pointerY - (cat.y + 210 * root.catScale)) / (230 * root.catScale))) : 0
        gazeStrength: bridge.pointerValid ? ((root.menuOpen || root.editorOpen || root.remindOpen) ? 0.25 : 1.0) : 0.0
    }

    function pickNextRoamTarget() {
        var b = bridge.screenBounds();
        if (!b || b.maxX === undefined)
            return;
        if (!root.roamInit) {
            root.roamPosX = b.x;
            root.roamPosY = b.y;
            root.roamInit = true;
        }
        var apps = bridge.visibleAppWindows();
        root.roamAppName = "";
        if (apps && apps.length > 0 && Math.random() < 0.50) {
            var app = apps[Math.floor(Math.random() * apps.length)];
            // Stand on top edge or right beside the app window
            var tx = app.x + app.w * (0.2 + Math.random() * 0.6) - 330;
            var ty = (Math.random() < 0.65) ? (app.y - 568) : (app.y + app.h - 568);
            root.roamTargetX = Math.max(b.minX, Math.min(b.maxX, tx));
            root.roamTargetY = Math.max(b.minY, Math.min(b.maxY, ty));
            root.roamAppName = app.name || "that app";
        } else {
            // Unexpected anywhere on screen, including edges
            if (Math.random() < 0.35) {
                var edge = Math.floor(Math.random() * 4);
                if (edge === 0) { root.roamTargetX = b.minX; root.roamTargetY = b.minY + Math.random() * (b.maxY - b.minY); }
                else if (edge === 1) { root.roamTargetX = b.maxX; root.roamTargetY = b.minY + Math.random() * (b.maxY - b.minY); }
                else if (edge === 2) { root.roamTargetX = b.minX + Math.random() * (b.maxX - b.minX); root.roamTargetY = b.minY; }
                else { root.roamTargetX = b.minX + Math.random() * (b.maxX - b.minX); root.roamTargetY = b.maxY; }
            } else {
                root.roamTargetX = b.minX + Math.random() * (b.maxX - b.minX);
                root.roamTargetY = b.minY + Math.random() * (b.maxY - b.minY);
            }
        }
        root.roamSpeed = 2.2 + Math.random() * 2.2;
        root.roamMoving = true;
    }

    Timer {
        id: patrolTimer
        interval: 16
        repeat: true
        running: root.autoRun && !root.menuOpen && !root.editorOpen && !root.remindOpen && !bridge.dragging && !root.pillVisible && engine.visible
        onTriggered: {
            if (!root.roamInit) {
                root.pickNextRoamTarget();
                return;
            }
            if (!root.roamMoving) {
                root.roamWaitTicks--;
                if (root.roamWaitTicks <= 0)
                    root.pickNextRoamTarget();
                return;
            }
            var dx = root.roamTargetX - root.roamPosX;
            var dy = root.roamTargetY - root.roamPosY;
            var dist = Math.hypot(dx, dy);
            if (dist <= root.roamSpeed + 1.0) {
                root.roamPosX = root.roamTargetX;
                root.roamPosY = root.roamTargetY;
                bridge.moveWindowTo(Math.round(root.roamPosX), Math.round(root.roamPosY));
                root.roamMoving = false;
                root.roamWaitTicks = 80 + Math.floor(Math.random() * 140);
                if (root.roamAppName !== "") {
                    var r = Math.random();
                    if (r < 0.45) {
                        cat.triggerRoar(0.85);
                        if (!engine.muted)
                            engine.say("Kicked " + root.roamAppName + "!");
                    } else {
                        cat.standing = true;
                        cat.triggerPop(0.8);
                        if (!engine.muted)
                            engine.say("Playing with " + root.roamAppName + "~");
                    }
                } else if (Math.random() < 0.35) {
                    cat.standing = !cat.standing;
                }
                return;
            }
            if (Math.abs(dx) > 0.5)
                cat.facing = (dx >= 0) ? 1 : -1;
            root.roamPosX += (dx / dist) * root.roamSpeed;
            root.roamPosY += (dy / dist) * root.roamSpeed;
            bridge.moveWindowTo(Math.round(root.roamPosX), Math.round(root.roamPosY));
        }
    }

    Timer {
        id: reminderTimer
        repeat: false
        onTriggered: {
            if (root.pendingReminderText !== "") {
                cat.standing = true;
                cat.triggerPop(1.0);
                engine.say("Reminder: " + root.pendingReminderText);
                root.pendingReminderText = "";
            }
        }
    }

    // ---------------------------------------------------------------- global pointer handling
    // Sits above the cat but below every piece of UI. Inside the input mask, a left-press on
    // the cat pokes it, a drag moves the window, and a right-press opens the quick menu.
    MouseArea {
        id: globalArea
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        enabled: !root.editorOpen

        property real pressX: 0
        property real pressY: 0
        property real lastX: 0
        property real lastY: 0
        property bool draggingNow: false

        onPressed: function (mouse) {
            if (mouse.button === Qt.RightButton) {
                if (root.menuOpen) {
                    root.menuOpen = false;
                } else {
                    root.openMenu(mouse.x - 24, mouse.y - 16);
                }
                return;
            }
            if (root.menuOpen) {
                root.menuOpen = false;
                return;
            }
            pressX = mouse.x;
            pressY = mouse.y;
            lastX = mouse.x;
            lastY = mouse.y;
            draggingNow = false;
        }
        onPositionChanged: function (mouse) {
            if (!pressed || (mouse.buttons & Qt.RightButton))
                return;
            var dx = mouse.x - pressX;
            var dy = mouse.y - pressY;
            if (!draggingNow && (dx * dx + dy * dy) > 42) {
                draggingNow = true;
                bridge.beginDrag();
            }
            if (draggingNow) {
                if (!bridge.pointerValid)
                    bridge.dragByLocal(mouse.x - lastX, mouse.y - lastY);
                else
                    bridge.dragUpdate();
            }
            lastX = mouse.x;
            lastY = mouse.y;
        }
        onReleased: function (mouse) {
            if (mouse.button !== Qt.LeftButton)
                return;
            if (draggingNow) {
                draggingNow = false;
                bridge.endDrag();
            } else {
                bridge.poke();
            }
        }
        onCanceled: {
            if (draggingNow) {
                draggingNow = false;
                bridge.endDrag();
            }
        }
    }

    // ---------------------------------------------------------------- speech bubble
    PetBubble {
        id: bubble
        x: Math.max(10, Math.min(root.width - width - 10, cat.x + 270 * root.catScale - width / 2))
        y: cat.y + 68 * root.catScale - height
        fullText: engine.bubbleText
        shownText: engine.visibleText
        speaker: String(engine.activeMode.name || "")
        accent: engine.accentColor
        typing: engine.speaking && engine.visibleText.length < engine.bubbleText.length
        active: engine.speaking
        serial: engine.bubbleSerial
        tailShift: -16

        onVisibleChanged: root.recomputeMask()
        onXChanged: root.recomputeMask()
        onYChanged: root.recomputeMask()
        onWidthChanged: root.recomputeMask()
        onHeightChanged: root.recomputeMask()
    }

    // ---------------------------------------------------------------- hover pill
    HoverPill {
        id: pill
        x: Math.max(8, Math.min(root.width - width - 8, cat.x + 270 * root.catScale - width / 2))
        y: Math.min(root.height - height - 6, cat.y + 520 * root.catScale + 6)
        visible: root.pillVisible
        accent: engine.accentColor

        onVisibleChanged: root.recomputeMask()
        onSayClicked: {
            if (engine.muted)
                root.openMenu(pill.x + pill.width - menu.width - 6, pill.y + pill.height + 8);
            else
                engine.ask();
        }
        onMenuClicked: root.openMenu(pill.x + pill.width - menu.width - 6, pill.y + pill.height + 8)
    }

    readonly property bool pillVisible: {
        if (!bridge.pointerValid || !engine.hoverPill || root.menuOpen || root.editorOpen || bridge.dragging)
            return false;
        if (bubble.visible)
            return false;
        var px = bridge.pointerX;
        var py = bridge.pointerY;
        if (pill.containsPoint(px, py))
            return true;
        return root.pointNearCat(px, py, 62);
    }

    // ---------------------------------------------------------------- quick menu
    QuickMenu {
        id: menu
        x: Math.max(8, Math.min(root.width - width - 8, root.menuX))
        y: Math.max(8, Math.min(root.height - height - 8, root.menuY))
        opened: root.menuOpen
        modesModel: engine.modes
        activeModeId: engine.activeModeId
        muted: engine.muted
        checkInMinutes: engine.checkInMinutes
        alwaysOnTop: engine.alwaysOnTop
        hoverPill: engine.hoverPill
        standing: cat.standing
        running: root.autoRun
        accent: engine.accentColor

        onVisibleChanged: root.recomputeMask()
        onXChanged: root.recomputeMask()
        onYChanged: root.recomputeMask()
        onHeightChanged: root.recomputeMask()

        onModeSelected: function (id) {
            root.menuOpen = false;
            engine.switchMode(id, true);
        }
        onSayRequested: {
            root.menuOpen = false;
            engine.ask();
        }
        onRemindRequested: {
            root.menuOpen = false;
            root.remindOpen = true;
            bridge.requestKeyboard();
            remindField.forceActiveFocus();
        }
        onEditRequested: {
            root.menuOpen = false;
            root.openEditor();
        }
        onMuteToggled: engine.setMuted(!engine.muted)
        onStandToggled: cat.standing = !cat.standing
        onRunToggled: root.autoRun = !root.autoRun
        onCheckInSet: function (minutes) { engine.setCheckInMinutes(minutes); }
        onPinToggled: engine.setAlwaysOnTop(!engine.alwaysOnTop)
        onHoverToggled: engine.setHoverPill(!engine.hoverPill)
        onHideRequested: {
            root.menuOpen = false;
            bridge.hideOverlay();
        }
        onQuitRequested: {
            root.menuOpen = false;
            bridge.quitApp();
        }
    }

    // ---------------------------------------------------------------- reminder popup
    Rectangle {
        id: remindPanel
        visible: root.remindOpen
        x: (root.width - width) / 2
        y: 230
        width: 280
        height: remindCol.implicitHeight + 22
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
            id: remindCol
            x: 12
            y: 11
            width: parent.width - 24
            spacing: 8

            Text {
                text: "REMIND ME"
                font.family: Theme.mono
                font.bold: true
                font.pixelSize: 12
                font.letterSpacing: 2.0
                color: Theme.ink
            }

            InkField {
                id: remindField
                width: parent.width
                placeholder: "Type reminder message…"
            }

            Row {
                width: parent.width
                spacing: 5
                Repeater {
                    model: [1, 5, 15, 30]
                    InkButton {
                        text: modelData + "m"
                        tone: "chip"
                        selected: root.remindMinutes === modelData
                        fontSize: 10
                        padH: 8
                        onClicked: root.remindMinutes = modelData
                    }
                }
            }

            Row {
                width: parent.width
                spacing: 6
                InkButton {
                    width: (parent.width - 6) / 2
                    text: "Set"
                    tone: "primary"
                    accent: engine.accentColor
                    fontSize: 11
                    onClicked: {
                        var msg = remindField.text.trim();
                        if (msg !== "") {
                            root.pendingReminderText = msg;
                            reminderTimer.interval = root.remindMinutes * 60 * 1000;
                            reminderTimer.restart();
                            engine.say("Okay! I'll remind you in " + root.remindMinutes + "m.");
                        }
                        remindField.text = "";
                        root.remindOpen = false;
                    }
                }
                InkButton {
                    width: (parent.width - 6) / 2
                    text: "Cancel"
                    tone: "ghost"
                    fontSize: 11
                    onClicked: root.remindOpen = false
                }
            }
        }
        onVisibleChanged: root.recomputeMask()
    }

    // ---------------------------------------------------------------- mode editor
    ModeEditor {
        id: editor
        objectName: "modeEditor"
        anchors.fill: parent
        opened: root.editorOpen
        initialModeId: root.editorModeId
        onCloseRequested: root.closeEditor()
    }

    // ---------------------------------------------------------------- helpers
    function pointNearCat(px, py, pad) {
        var hs = cat.hitShapes;
        if (!hs || hs.length === 0)
            return false;
        var sc = root.catScale;
        var lx = (px - cat.x) / sc;
        var ly = (py - cat.y) / sc;
        var padLocal = pad / sc;
        for (var i = 0; i < hs.length; ++i) {
            var s = hs[i];
            if (s.kind !== "ellipse")
                continue;
            var cxLocal = (cat.facing < 0) ? (540.0 - s.cx) : s.cx;
            var dx = lx - cxLocal;
            var dy = ly - s.cy;
            var a = ((cat.facing < 0) ? -s.angle : s.angle) * Math.PI / 180;
            var c = Math.cos(a);
            var sn = Math.sin(a);
            var rx = s.rx;
            var ry = s.ry;
            if (i <= 3) {            // torso + paws + head
                rx += padLocal;
                ry += padLocal;
            } else if (i <= 5) {     // ears
                rx += padLocal * 0.25;
                ry += padLocal * 0.25;
            } else {                 // tail segments
                rx += 8;
                ry += 8;
            }
            var u = (dx * c + dy * sn) / rx;
            var v = (-dx * sn + dy * c) / ry;
            if (u * u + v * v <= 1.0)
                return true;
        }
        return false;
    }

    function openMenu(x, y) {
        if (root.editorOpen)
            return;
        root.menuX = x;
        root.menuY = y;
        root.menuOpen = true;
        bridge.requestKeyboard();
    }

    function openEditor() {
        root.menuOpen = false;
        root.editorModeId = engine.activeModeId;
        root.editorOpen = true;
    }

    function closeEditor() {
        root.editorOpen = false;
    }

    function uiShape(item, pad, radius) {
        var p = item.mapToItem(root, 0, 0);
        return {
            kind: "round",
            x: p.x - pad,
            y: p.y - pad,
            w: item.width + pad * 2,
            h: item.height + pad * 2,
            r: radius
        };
    }

    function recomputeMask() {
        var shapes = [];
        if (cat.visible) {
            var hs = cat.hitShapes;
            var sc = root.catScale;
            for (var i = 0; i < hs.length; ++i) {
                var s = hs[i];
                var cxLocal = (cat.facing < 0) ? (540.0 - s.cx) : s.cx;
                shapes.push({
                    kind: "ellipse",
                    cx: cxLocal * sc + cat.x,
                    cy: s.cy * sc + cat.y,
                    rx: s.rx * sc,
                    ry: s.ry * sc,
                    angle: (cat.facing < 0) ? -s.angle : s.angle
                });
            }
        }
        if (pill.visible)
            shapes.push(uiShape(pill, 3, 21));
        if (bubble.visible)
            shapes.push(uiShape(bubble, 3, 10));
        if (menu.visible)
            shapes.push(uiShape(menu, 4, 10));
        if (remindPanel.visible)
            shapes.push(uiShape(remindPanel, 4, 10));
        if (root.editorOpen)
            shapes.push({ kind: "rect", x: 0, y: 0, w: root.width, h: root.height });
        bridge.setHitShapes(shapes);
        maskCalls++;
    }

    onRemindOpenChanged: {
        bridge.setEditorOpen(editorOpen || remindOpen);
        root.recomputeMask();
    }

    onEditorOpenChanged: {
        bridge.setEditorOpen(editorOpen || remindOpen);
        root.recomputeMask();
    }

    Connections {
        target: cat
        function onHitShapesChanged() { root.recomputeMask(); }
    }

    Connections {
        target: bridge
        function onMenuRequested() { root.openMenu(root.width - 310, 140); }
        function onEditorRequested() { root.openEditor(); }
        function onPoked() { cat.triggerPoke(1.0); }
        function onPointerMoved() { if (bridge.dragging) bridge.dragUpdate(); }
    }

    Connections {
        target: engine
        function onMoodJolted(modeId, fromUser) {
            if (fromUser)
                cat.triggerModeJolt();
        }
    }

    Shortcut {
        sequence: "Escape"
        enabled: root.menuOpen && !root.editorOpen
        onActivated: root.menuOpen = false
    }

    Component.onCompleted: {
        root.recomputeMask();
    }
}
