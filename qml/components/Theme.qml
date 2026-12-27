pragma Singleton
import QtQuick

// "mechanoonna" palette: warm ink, slate, taupe, sand and cream with rust / orange / gold accents.
QtObject {
    readonly property color ink: "#1c1b19"
    readonly property color ink2: "#313130"
    readonly property color inkDeep: "#0e0b08"
    readonly property color slate: "#42413E"
    readonly property color slate2: "#565550"
    readonly property color taupe: "#837C6C"
    readonly property color taupe2: "#938A77"
    readonly property color sand: "#B4A68C"
    readonly property color sand2: "#CABA9C"
    readonly property color cream: "#EAD6B3"
    readonly property color creamHi: "#f0e4c5"
    readonly property color creamLight: "#fbf1c7"
    readonly property color rust: "#c5564a"
    readonly property color rustHot: "#d94e38"
    readonly property color orange: "#e0905c"
    readonly property color gold: "#f7df97"
    readonly property color olive: "#c2a571"

    readonly property color shadow: "#990e0b08"
    readonly property color shadowSoft: "#660e0b08"
    readonly property color scrim: "#b80e0b08"

    readonly property string display: "Liberation Serif"
    readonly property string body: "Noto Sans"
    readonly property string mono: "JetBrainsMono Nerd Font"

    readonly property var swatches: [
        "#d94e38", "#e0905c", "#f7df97", "#c2a571",
        "#c5564a", "#B4A68C", "#EAD6B3", "#938A77"
    ]

    function textOn(c) {
        // Pick cream or deep ink depending on the fill's perceived luminance.
        var lum = 0.299 * c.r + 0.587 * c.g + 0.114 * c.b;
        return lum > 0.56 ? inkDeep : creamLight;
    }

    function withAlpha(c, a) {
        return Qt.rgba(c.r, c.g, c.b, a);
    }
}
