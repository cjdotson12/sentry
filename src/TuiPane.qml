import QtQuick

// A bordered box with its title set into the top edge, like a TUI pane. The
// focused pane's border and title take the accent.
Item {
    id: pane
    property string title
    property string hint
    property bool active: false
    property real padding: Style.cw
    default property alias contents: body.data
    signal clicked()

    readonly property color edge: active ? Style.accent : Style.muted

    Rectangle {
        anchors.fill: parent
        anchors.topMargin: Math.round(Style.ch / 2)
        color: "transparent"
        border.width: 1
        border.color: pane.edge
        radius: Style.radius
    }

    MouseArea {
        anchors.fill: parent
        onPressed: mouse => { pane.clicked(); mouse.accepted = false }
    }

    Rectangle {
        visible: pane.title !== ""
        x: Math.round(Style.cw * 1.5)
        height: Style.ch
        width: titleText.implicitWidth + Style.cw
        color: Style.bg
        TuiText {
            id: titleText
            anchors.centerIn: parent
            text: pane.title
            color: pane.active ? Style.accent : Style.fg
            font.bold: pane.active
        }
    }

    Rectangle {
        visible: pane.hint !== ""
        anchors.right: parent.right
        anchors.rightMargin: Math.round(Style.cw * 1.5)
        height: Style.ch
        width: hintText.implicitWidth + Style.cw
        color: Style.bg
        TuiText {
            id: hintText
            anchors.centerIn: parent
            text: pane.hint
            color: Style.muted
        }
    }

    Item {
        id: body
        anchors.fill: parent
        anchors.topMargin: Style.ch + 2
        anchors.leftMargin: pane.padding
        anchors.rightMargin: pane.padding
        anchors.bottomMargin: Math.round(Style.ch / 2)
        clip: true
    }
}
