import QtQuick

// A dimmed backdrop with a centered pane, for help and confirmations.
Rectangle {
    id: overlay
    property string title
    property real paneWidth: Style.cw * 64
    property real paneHeight: Style.ch * 12
    default property alias contents: pane.contents

    anchors.fill: parent
    color: Qt.rgba(0, 0, 0, 0.6)
    visible: false
    opacity: visible ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: 90 } }

    MouseArea { anchors.fill: parent; hoverEnabled: true }

    Rectangle {
        anchors.centerIn: parent
        width: pane.width + Style.cw * 2
        height: pane.height + Style.ch
        color: Style.bg
        radius: Style.radius
        TuiPane {
            id: pane
            anchors.centerIn: parent
            width: Math.min(overlay.paneWidth, overlay.width - Style.cw * 6)
            height: Math.min(overlay.paneHeight, overlay.height - Style.ch * 4)
            title: overlay.title
            active: true
            padding: Style.cw * 2
        }
    }
}
