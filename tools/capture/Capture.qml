import QtQuick
import "../qml"

// Offscreen capture stage: the real Overlay.qml composited over a warm crop of the desktop
// wallpaper so contact sheets show the pet the way it actually sits on the desktop.
Item {
    id: stage
    width: 660
    height: 650

    Image {
        anchors.fill: parent
        source: backdropUrl
        fillMode: Image.PreserveAspectCrop
        sourceSize: Qt.size(1320, 1300)
        smooth: true
        cache: false
        asynchronous: false
    }

    // gentle warm wash so inked UI keeps contrast over busy wallpaper
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#260e0b08" }
            GradientStop { position: 0.55; color: "#0d0e0b08" }
            GradientStop { position: 1.0; color: "#4d0e0b08" }
        }
    }

    Overlay {
        id: overlay
        anchors.fill: parent
    }
}
