import QtQuick

TuiOverlay {
    id: help
    title: qsTr(" Keys ")
    paneWidth: Style.cw * 70
    paneHeight: Style.ch * (rows.length + 4)

    readonly property var rows: [
        ["1  2  3", qsTr("Home, Network, Wi-Fi & Traffic")],
        ["Tab", qsTr("Next pane (Shift+Tab: previous)")],
        ["j  k  ↑  ↓", qsTr("Move through a list")],
        ["Space", qsTr("Run this view's scan or refresh")],
        ["Enter", qsTr("Open, or check the selected device")],
        ["x", qsTr("Stop the running scan")],
        ["a", qsTr("Use admin rights for deeper scans")],
        ["m", qsTr("Switch between device list and map")],
        ["/", qsTr("Filter devices (Esc clears)")],
        ["c", qsTr("Show the commands sentry runs")],
        ["i", qsTr("Install missing tools")],
        ["?", qsTr("Show or hide these keys")],
        ["q", qsTr("Quit")]
    ]

    Column {
        anchors.fill: parent
        Repeater {
            model: help.rows
            Row {
                required property var modelData
                height: Style.ch
                TuiText {
                    width: Style.cw * 14
                    height: Style.ch
                    text: modelData[0]
                    color: Style.accent
                    font.bold: true
                }
                TuiText { height: Style.ch; text: modelData[1] }
            }
        }
    }
}
