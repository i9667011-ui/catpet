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
    property bool autoRun: true
    property real catScale: 0.34
    property real menuX: 340
    property real menuY: 160
    property string editorModeId: ""
    property int maskCalls: 0

    readonly property bool isRunningNow: autoRun && !menuOpen && !editorOpen && !bridge.dragging && !pillVisible

    // ---------------------------------------------------------------- the cat
    CatRig {
        id: cat
        objectName: "cat"
        x: 228
        y: 416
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
        gazeStrength: bridge.pointerValid ? ((root.menuOpen || root.editorOpen) ? 0.25 : 1.0) : 0.0

        onXChanged: root.recomputeMask()
    }

    Timer {
        id: patrolTimer
        interval: 16
        repeat: true
        running: root.isRunningNow && engine.visible
        onTriggered: {
            var minX = 28;
            var maxX = root.width - 600 * root.catScale - 28;
            var step = 2.4 * cat.facing;
            var nx = cat.x + step;
            if (nx >= maxX) {
                nx = maxX;
                cat.facing = -1;
            } else if (nx <= minX) {
                nx = minX;
                cat.facing = 1;
            }
            cat.x = nx;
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
        onPromptRequested: {
            root.menuOpen = false;
            engine.prompt();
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
        if (root.editorOpen)
            shapes.push({ kind: "rect", x: 0, y: 0, w: root.width, h: root.height });
        bridge.setHitShapes(shapes);
        maskCalls++;
    }

    onEditorOpenChanged: {
        bridge.setEditorOpen(editorOpen);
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
