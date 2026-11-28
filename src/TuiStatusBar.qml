import QtQuick

// The footer: the current view in reverse video, what's happening, and the
// keys that work right now.
Rectangle {
    id: bar
    property string mode
    property string message
    property color messageColor: Style.dim
    property bool working: false
    property var hints: [] // [[key, label], ...]

    height: Style.ch
    color: Style.surface

    Row {
        id: left
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        spacing: Style.cw

        Rectangle {
            height: bar.height
            width: modeText.implicitWidth + Style.cw * 2
            color: Style.accent
            TuiText {
                id: modeText
                anchors.centerIn: parent
                text: bar.mode
                color: Style.onAccent
                font.bold: true
            }
        }
        TuiSpinner {
            running: bar.working
            visible: bar.working
            height: bar.height
        }
    }

    TuiText {
        anchors.left: left.right
        anchors.leftMargin: Style.cw
        anchors.right: hintRow.left
        anchors.rightMargin: Style.cw * 2
        height: bar.height
        text: bar.message
        color: bar.messageColor
    }

    Row {
        id: hintRow
        anchors.right: parent.right
        anchors.rightMargin: Style.cw
        height: bar.height
        spacing: Style.cw * 2
        Repeater {
            model: bar.hints
            Row {
                required property var modelData
                height: bar.height
                spacing: Style.cw * 0.6
                TuiText { height: parent.height; text: modelData[0]; color: Style.accent; font.bold: true }
                TuiText { height: parent.height; text: modelData[1]; color: Style.dim }
            }
        }
    }
}
