import QtQuick

// What sentry is doing, in words, newest at the bottom. With `c` on, each
// step also shows the exact command, for anyone curious.
TuiPane {
    id: pane
    property bool showCommands: false
    property alias list: log
    title: qsTr(" Activity ")
    hint: showCommands ? qsTr("commands shown · c") : qsTr("c shows commands")

    TuiList {
        id: log
        anchors.fill: parent
        active: pane.active
        model: scanner.activity
        highlight: null
        onCountChanged: positionViewAtEnd()

        delegate: Column {
            id: entry
            required property var model
            width: ListView.view.width
            Row {
                height: Style.ch
                spacing: Style.cw
                TuiText { height: Style.ch; text: entry.model.time; color: Style.muted }
                TuiText {
                    height: Style.ch
                    width: entry.width - Style.cw * 10
                    text: entry.model.text
                    color: entry.model.kind === "error" ? Style.red
                         : entry.model.kind === "warn" ? Style.yellow
                         : entry.model.kind === "ok" ? Style.green : Style.fg
                }
            }
            TuiText {
                visible: pane.showCommands && entry.model.command !== ""
                height: visible ? Style.ch : 0
                leftPadding: Style.cw * 10
                width: entry.width
                text: "$ " + entry.model.command
                color: Style.cyan
            }
        }
    }
}
