import QtQuick
import QtQuick.Layouts

// "Scan my network": devices (as a list or a map) beside what the selected
// one exposes, with the activity log underneath.
Item {
    id: view
    property bool current: false
    property bool showCommands: false
    property int focusPane: 0 // 0 devices, 1 details, 2 activity
    property int selected: 0
    property bool showMap: false
    readonly property bool filtering: filterInput.activeFocus

    readonly property string mode: qsTr("NETWORK")
    readonly property var hints: filtering
        ? [["Enter", qsTr("done")], ["Esc", qsTr("clear")]]
        : scanner.busy
          ? [["x", qsTr("stop")], ["Tab", qsTr("pane")], ["c", qsTr("commands")], ["?", qsTr("keys")]]
          : [["Space", qsTr("scan")], ["Enter", qsTr("check device")], ["a", qsTr("admin")],
             ["m", showMap ? qsTr("list") : qsTr("map")], ["/", qsTr("filter")], ["?", qsTr("keys")]]

    readonly property var device: {
        scanner.revision
        scanner.devices.count
        return scanner.devices.get(selected)
    }

    function primary() { scanner.scan() }
    function moveBy(step) {
        if (focusPane === 0) {
            if (scanner.devices.count > 0)
                selected = Math.max(0, Math.min(scanner.devices.count - 1, selected + step))
        } else if (focusPane === 1) {
            portList.moveBy(step)
        } else {
            activityPane.list.moveBy(step)
        }
    }
    function cyclePane(step) { focusPane = (focusPane + step + 3) % 3 }

    Connections {
        target: scanner.devices
        function onCountChanged() {
            if (view.selected >= scanner.devices.count)
                view.selected = Math.max(0, scanner.devices.count - 1)
        }
    }

    readonly property bool keys: current && !win.modal && !filtering
    Shortcut { enabled: view.keys; sequences: ["J", "Down"]; onActivated: view.moveBy(1) }
    Shortcut { enabled: view.keys; sequences: ["K", "Up"]; onActivated: view.moveBy(-1) }
    Shortcut { enabled: view.keys; sequences: ["Tab"]; onActivated: view.cyclePane(1) }
    Shortcut { enabled: view.keys; sequences: ["Shift+Tab", "Backtab"]; onActivated: view.cyclePane(-1) }
    Shortcut {
        enabled: view.keys && !scanner.busy && view.device.ip !== undefined
        sequences: ["Return", "Enter"]
        onActivated: scanner.scanDevice(view.device.ip)
    }
    Shortcut { enabled: view.keys; sequence: "X"; onActivated: scanner.cancel() }
    Shortcut { enabled: view.keys && !scanner.busy; sequence: "A"; onActivated: scanner.elevated = !scanner.elevated }
    Shortcut { enabled: view.keys; sequence: "M"; onActivated: view.showMap = !view.showMap }
    Shortcut {
        enabled: view.keys
        sequence: "/"
        onActivated: { view.focusPane = 0; filterInput.forceActiveFocus() }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Style.cw
        spacing: 0

        // What's being scanned, how, and how far along it is.
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: Style.ch * 1.5
            Row {
                anchors.verticalCenter: parent.verticalCenter
                x: Style.cw
                spacing: Style.cw * 2
                TuiText {
                    text: scanner.subnet !== ""
                          ? qsTr("Network %1 on %2").arg(scanner.subnet).arg(scanner.interfaceName)
                          : qsTr("Not connected to a network")
                    color: Style.bright
                }
                TuiText {
                    visible: scanner.gateway !== ""
                    text: qsTr("router %1").arg(scanner.gateway)
                    color: Style.dim
                }
                TuiText {
                    text: scanner.elevated ? qsTr("◆ admin scan") : qsTr("◇ standard scan")
                    color: scanner.elevated ? Style.accent : Style.dim
                }
                TuiText {
                    visible: scanner.busy
                    text: qsTr("step %1 of 2").arg(scanner.step)
                          + (scanner.progress >= 0
                             ? "  " + Style.meter(scanner.progress, 16) + " " + Math.round(scanner.progress * 100) + "%"
                             : "")
                    color: Style.accent
                }
                TuiText {
                    id: sweep
                    // Until nmap reports a percentage, a block sweeps back and forth.
                    visible: scanner.busy && scanner.progress < 0
                    property int pos: 0
                    text: "░".repeat(pos) + "▓▓" + "░".repeat(14 - pos)
                    color: Style.accent
                    Timer {
                        running: sweep.visible
                        repeat: true
                        interval: 90
                        property int dir: 1
                        onTriggered: {
                            if (sweep.pos + dir < 0 || sweep.pos + dir > 14) dir = -dir
                            sweep.pos += dir
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Style.cw

            TuiPane {
                id: devicePane
                Layout.fillHeight: true
                // Sized from the view, not the layout, so the layout doesn't loop.
                Layout.preferredWidth: Math.round((view.width - Style.cw * 3) * (view.showMap ? 0.6 : 0.46))
                title: view.showMap ? qsTr(" Map ") : qsTr(" Devices ")
                hint: scanner.devices.count > 0
                      ? (scanner.newCount > 0 ? qsTr("%1 · %2 new").arg(scanner.devices.count).arg(scanner.newCount)
                                              : String(scanner.devices.count))
                      : ""
                active: view.focusPane === 0
                onClicked: view.focusPane = 0

                // Filter line, shown while typing or while a filter is set.
                Row {
                    id: filterRow
                    visible: view.filtering || scanner.devices.text !== ""
                    height: visible ? Style.ch : 0
                    width: parent.width
                    TuiText { height: Style.ch; text: "/ "; color: Style.accent; font.bold: true }
                    TextInput {
                        id: filterInput
                        width: parent.width - Style.cw * 3
                        height: Style.ch
                        verticalAlignment: TextInput.AlignVCenter
                        font.family: Style.mono
                        font.pixelSize: Style.size
                        color: Style.bright
                        selectionColor: Style.selection
                        cursorDelegate: Rectangle { width: Style.cw; color: Style.accent; opacity: 0.7 }
                        text: scanner.devices.text
                        onTextEdited: { scanner.devices.text = text; view.selected = 0 }
                        Keys.onReturnPressed: focus = false
                        Keys.onEnterPressed: focus = false
                        Keys.onEscapePressed: { scanner.devices.text = ""; focus = false }
                    }
                }

                TuiList {
                    id: deviceList
                    visible: !view.showMap
                    anchors.fill: parent
                    anchors.topMargin: filterRow.height
                    active: view.focusPane === 0
                    model: scanner.devices
                    currentIndex: view.selected

                    delegate: Item {
                        id: row
                        required property var model
                        required property int index
                        width: ListView.view.width
                        height: Style.ch
                        MouseArea {
                            anchors.fill: parent
                            onClicked: { view.selected = row.index; view.focusPane = 0 }
                            onDoubleClicked: if (!scanner.busy) scanner.scanDevice(row.model.ip)
                        }
                        Row {
                            x: Style.cw
                            height: Style.ch
                            spacing: Style.cw
                            TuiText {
                                width: Style.cw * 2
                                height: Style.ch
                                text: row.model.isGateway ? "⌂" : row.model.isSelf ? "●" : "·"
                                color: row.model.isGateway || row.model.isSelf ? Style.accent : Style.muted
                            }
                            TuiText { width: Style.cw * 16; height: Style.ch; text: row.model.ip; color: Style.bright }
                            TuiText {
                                width: row.width - Style.cw * 30
                                height: Style.ch
                                text: row.model.isSelf ? qsTr("%1 (this machine)").arg(row.model.label) : row.model.label
                                color: Style.fg
                            }
                        }
                        Row {
                            anchors.right: parent.right
                            anchors.rightMargin: Style.cw
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: Style.cw / 2
                            TuiText {
                                visible: row.model.isNew
                                height: Style.ch
                                text: qsTr("NEW")
                                color: Style.magenta
                                font.bold: true
                            }
                            TuiBadge { risk: row.model.risk; implicitWidth: Style.cw * 7 }
                        }
                    }
                }

                NetworkMap {
                    visible: view.showMap
                    anchors.fill: parent
                    anchors.topMargin: filterRow.height
                    selected: view.selected
                    onPicked: index => { view.selected = index; view.focusPane = 0 }
                }

                // Empty state: what to do first, and the one rule.
                Column {
                    visible: scanner.devices.count === 0 && !view.filtering
                    anchors.centerIn: parent
                    width: parent.width - Style.cw * 4
                    spacing: Style.ch / 2
                    TuiText {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: scanner.busy ? qsTr("Looking for devices…")
                              : scanner.devices.text !== "" ? qsTr("No devices match “%1”.").arg(scanner.devices.text)
                              : qsTr("Press Space to scan your network.")
                        color: Style.bright
                    }
                    TuiText {
                        visible: !scanner.busy && scanner.devices.text === ""
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                        text: qsTr("Press a first for an admin scan, which finds quiet devices and guesses each one's operating system.")
                        color: Style.muted
                    }
                }
            }

            TuiPane {
                id: detailPane
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: view.device.ip ? " " + view.device.ip + " " : qsTr(" Details ")
                hint: view.device.scanned ? qsTr("%n open ports", "", view.device.portCount)
                                          : (view.device.ip ? qsTr("Enter checks it") : "")
                active: view.focusPane === 1
                onClicked: view.focusPane = 1

                Column {
                    id: facts
                    visible: view.device.ip !== undefined
                    width: parent.width
                    Repeater {
                        model: [
                            [qsTr("Name"), view.device.label || ""],
                            [qsTr("Maker"), view.device.vendor || qsTr("unknown")],
                            [qsTr("MAC"), view.device.mac || qsTr("unknown (an admin scan finds it)")],
                            [qsTr("System"), view.device.os || (scanner.elevated ? qsTr("not detected")
                                                                                 : qsTr("an admin scan guesses it"))]
                        ]
                        Row {
                            required property var modelData
                            height: Style.ch
                            TuiText { width: Style.cw * 11; height: Style.ch; text: modelData[0]; color: Style.muted }
                            TuiText { width: facts.width - Style.cw * 11; height: Style.ch; text: modelData[1] }
                        }
                    }
                    Item { width: 1; height: Style.ch / 2 }
                    TuiText {
                        text: view.device.scanned
                              ? (view.device.portCount > 0 ? qsTr("Open to the network") : qsTr("Nothing open among the 100 most common ports. Good."))
                              : qsTr("Not checked yet. Press Enter to see what it exposes.")
                        color: view.device.scanned && view.device.portCount === 0 ? Style.green : Style.dim
                        font.bold: view.device.portCount > 0
                    }
                    Item { width: 1; height: Style.ch / 2 }
                }

                TuiList {
                    id: portList
                    anchors.fill: parent
                    anchors.topMargin: facts.height
                    active: view.focusPane === 1
                    model: view.device.ports || []
                    spacing: Style.ch / 3

                    delegate: Item {
                        id: port
                        required property var modelData
                        width: ListView.view.width
                        height: portColumn.height
                        Column {
                            id: portColumn
                            x: Style.cw
                            width: parent.width - Style.cw * 2
                            Row {
                                height: Style.ch
                                spacing: Style.cw
                                TuiBadge { risk: port.modelData.risk; anchors.verticalCenter: parent.verticalCenter }
                                TuiText {
                                    height: Style.ch
                                    text: port.modelData.number + "/" + port.modelData.protocol
                                    color: Style.bright
                                    width: Style.cw * 10
                                }
                                TuiText { height: Style.ch; text: port.modelData.name; font.bold: true }
                            }
                            TuiText {
                                width: parent.width
                                leftPadding: Style.cw * 8
                                text: port.modelData.text
                                wrapMode: Text.WordWrap
                                elide: Text.ElideNone
                                color: Style.dim
                            }
                            TuiText {
                                visible: port.modelData.product !== ""
                                width: parent.width
                                leftPadding: Style.cw * 8
                                text: port.modelData.product
                                color: Style.muted
                            }
                        }
                    }
                }
            }
        }

        ActivityPane {
            id: activityPane
            Layout.fillWidth: true
            Layout.preferredHeight: Style.ch * (view.showCommands ? 9 : 7)
            active: view.focusPane === 2
            showCommands: view.showCommands
            onClicked: view.focusPane = 2
        }
    }
}
