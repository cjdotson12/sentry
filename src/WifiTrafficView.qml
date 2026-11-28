import QtQuick
import QtQuick.Layouts

// "Wi-Fi & traffic": nearby networks and how safe they are, the selected
// network in detail with channel crowding, and live connections and
// listening ports.
Item {
    id: view
    property bool current: false
    property bool showCommands: false
    property int focusPane: 0 // 0 wifi, 1 connections, 2 listening

    readonly property string mode: qsTr("WI-FI & TRAFFIC")
    readonly property var hints: [["Space", qsTr("rescan Wi-Fi")], ["Tab", qsTr("pane")], ["j k", qsTr("move")],
                                  ["c", qsTr("commands")], ["?", qsTr("keys")]]

    readonly property var network: {
        wifi.channels // re-read after every refresh
        const row = wifiList.currentIndex >= 0 ? wifi.networks.get(wifiList.currentIndex) : null
        return row && row.bssid ? row : wifi.current
    }

    function primary() { wifi.refresh() }
    function moveBy(step) { [wifiList, connectionList, listenList][focusPane].moveBy(step) }
    function cyclePane(step) { focusPane = (focusPane + step + 3) % 3 }

    onCurrentChanged: if (current) wifi.refresh()

    readonly property bool keys: current && !win.modal
    Shortcut { enabled: view.keys; sequences: ["J", "Down"]; onActivated: view.moveBy(1) }
    Shortcut { enabled: view.keys; sequences: ["K", "Up"]; onActivated: view.moveBy(-1) }
    Shortcut { enabled: view.keys; sequences: ["Tab"]; onActivated: view.cyclePane(1) }
    Shortcut { enabled: view.keys; sequences: ["Shift+Tab", "Backtab"]; onActivated: view.cyclePane(-1) }

    function reachText(reach) {
        return reach === "internet" ? qsTr("internet") : reach === "local network" ? qsTr("local network")
                                                                                   : qsTr("this machine")
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Style.cw
        spacing: Style.ch / 2

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            Layout.preferredHeight: Math.round((view.height - Style.ch * 2) * 0.46)
            spacing: Style.cw

            TuiPane {
                Layout.fillHeight: true
                Layout.preferredWidth: Math.round((view.width - Style.cw * 3) * 0.52)
                title: qsTr(" Nearby Wi-Fi ")
                hint: wifi.busy ? qsTr("scanning…") : wifi.networks.count > 0 ? String(wifi.networks.count) : ""
                active: view.focusPane === 0
                onClicked: view.focusPane = 0

                TuiList {
                    id: wifiList
                    anchors.fill: parent
                    active: view.focusPane === 0
                    model: wifi.networks
                    delegate: Item {
                        id: row
                        required property var model
                        required property int index
                        width: ListView.view.width
                        height: Style.ch
                        MouseArea { anchors.fill: parent; onClicked: { wifiList.currentIndex = row.index; view.focusPane = 0 } }
                        Row {
                            x: Style.cw
                            height: Style.ch
                            spacing: Style.cw
                            TuiText {
                                width: Style.cw * 2
                                height: Style.ch
                                text: row.model.inUse ? "●" : ""
                                color: Style.accent
                            }
                            TuiText {
                                width: Style.cw * 5
                                height: Style.ch
                                text: Style.bars(row.model.signal)
                                color: row.model.signal >= 50 ? Style.green : row.model.signal >= 30 ? Style.yellow : Style.red
                            }
                            TuiText {
                                width: row.width - Style.cw * 30
                                height: Style.ch
                                text: row.model.ssid !== "" ? row.model.ssid : qsTr("(hidden network)")
                                color: row.model.ssid !== "" ? Style.bright : Style.muted
                                font.bold: row.model.inUse
                            }
                            TuiText {
                                width: Style.cw * 6
                                height: Style.ch
                                text: qsTr("ch %1").arg(row.model.channel)
                                color: Style.dim
                            }
                        }
                        TuiText {
                            anchors.right: parent.right
                            anchors.rightMargin: Style.cw
                            height: Style.ch
                            text: row.model.securityName
                            color: Style.riskColor(row.model.risk)
                        }
                    }
                }

                TuiText {
                    visible: wifi.error !== "" && wifi.networks.count === 0
                    anchors.centerIn: parent
                    text: wifi.error
                    color: Style.yellow
                }
            }

            TuiPane {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: view.network.ssid ? " " + view.network.ssid + " " : qsTr(" Network ")
                hint: view.network.inUse ? qsTr("connected") : ""
                padding: Style.cw * 1.5

                Column {
                    anchors.fill: parent
                    spacing: Style.ch / 3
                    visible: view.network.bssid !== undefined

                    Row {
                        spacing: Style.cw
                        height: Style.ch
                        TuiBadge { risk: view.network.risk || ""; anchors.verticalCenter: parent.verticalCenter }
                        TuiText {
                            height: Style.ch
                            text: view.network.securityName || ""
                            color: Style.riskColor(view.network.risk)
                            font.bold: true
                        }
                        TuiText {
                            height: Style.ch
                            text: qsTr("signal %1%  ·  %2 GHz  ·  channel %3").arg(view.network.signal)
                                      .arg(view.network.band === 5 ? "5" : "2.4").arg(view.network.channel)
                            color: Style.dim
                        }
                    }
                    TuiText {
                        width: parent.width
                        text: view.network.text || ""
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                    }
                    TuiText {
                        visible: view.network.inUse === true && view.network.risk === "high"
                        width: parent.width
                        text: qsTr("You're connected to this one. Avoid logging in to anything sensitive without a VPN.")
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                        color: Style.red
                    }
                    Item { width: 1; height: Style.ch / 3 }
                    TuiText { text: qsTr("Channel crowding"); color: Style.muted }
                    Repeater {
                        // The busiest channels, with this network's own highlighted.
                        model: wifi.channels.slice().sort((a, b) => b.count - a.count).slice(0, 6)
                        Row {
                            required property var modelData
                            height: Style.ch
                            spacing: Style.cw
                            TuiText {
                                width: Style.cw * 8
                                height: Style.ch
                                text: qsTr("ch %1").arg(modelData.channel)
                                color: modelData.channel === view.network.channel ? Style.accent : Style.dim
                            }
                            TuiText {
                                height: Style.ch
                                text: "█".repeat(Math.min(20, modelData.count)) + " " + modelData.count
                                color: modelData.channel === view.network.channel ? Style.accent : Style.muted
                            }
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
                Layout.fillHeight: true
                Layout.preferredWidth: Math.round((view.width - Style.cw * 3) * 0.52)
                title: qsTr(" Talking to ")
                hint: traffic.unusualCount > 0 ? qsTr("%n on unusual ports", "", traffic.unusualCount)
                                               : String(traffic.connections.count)
                active: view.focusPane === 1
                onClicked: view.focusPane = 1

                TuiList {
                    id: connectionList
                    anchors.fill: parent
                    active: view.focusPane === 1
                    model: traffic.connections
                    section.property: "process"
                    section.delegate: TuiText {
                        required property string section
                        height: Style.ch
                        text: section
                        color: Style.accent
                        font.bold: true
                    }
                    delegate: Item {
                        id: conn
                        required property var model
                        width: ListView.view.width
                        height: Style.ch
                        Row {
                            x: Style.cw * 2
                            height: Style.ch
                            spacing: Style.cw
                            TuiText { height: Style.ch; text: "→"; color: Style.muted }
                            TuiText {
                                width: conn.width - Style.cw * 28
                                height: Style.ch
                                text: (conn.model.peerHost || (conn.model.peerAddress.indexOf(":") >= 0
                                                               ? "[" + conn.model.peerAddress + "]"
                                                               : conn.model.peerAddress)) + ":" + conn.model.peerPort
                                      + (conn.model.count > 1 ? "  ×" + conn.model.count : "")
                                color: conn.model.unusual ? Style.yellow : Style.fg
                            }
                        }
                        TuiText {
                            anchors.right: parent.right
                            anchors.rightMargin: Style.cw
                            height: Style.ch
                            text: conn.model.unusual ? qsTr("unusual port") : view.reachText(conn.model.reach)
                            color: conn.model.unusual ? Style.yellow : Style.muted
                        }
                    }
                }
            }

            TuiPane {
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: qsTr(" Listening ")
                hint: qsTr("%n reachable from the network", "", traffic.exposedCount)
                active: view.focusPane === 2
                onClicked: view.focusPane = 2

                TuiList {
                    id: listenList
                    anchors.fill: parent
                    active: view.focusPane === 2
                    model: traffic.listening
                    delegate: Item {
                        id: listen
                        required property var model
                        required property int index
                        width: ListView.view.width
                        height: Style.ch * (ListView.isCurrentItem && listenList.active ? 3 : 1)
                        Row {
                            x: Style.cw
                            height: Style.ch
                            spacing: Style.cw
                            TuiBadge { risk: listen.model.exposed ? listen.model.risk : ""; anchors.verticalCenter: parent.verticalCenter; visible: true; opacity: listen.model.exposed ? 1 : 0 }
                            TuiText {
                                width: Style.cw * 9
                                height: Style.ch
                                text: listen.model.port + "/" + listen.model.protocol
                                color: Style.bright
                            }
                            TuiText {
                                width: Style.cw * 16
                                height: Style.ch
                                text: listen.model.process
                                color: Style.dim
                            }
                            TuiText {
                                width: listen.width - Style.cw * 48
                                height: Style.ch
                                text: listen.model.name
                            }
                        }
                        TuiText {
                            anchors.right: parent.right
                            anchors.rightMargin: Style.cw
                            height: Style.ch
                            text: listen.model.exposed ? qsTr("network") : qsTr("local only")
                            color: listen.model.exposed ? Style.yellow : Style.muted
                        }
                        TuiText {
                            visible: listen.height > Style.ch
                            y: Style.ch
                            x: Style.cw * 10
                            width: listen.width - Style.cw * 11
                            height: Style.ch * 2
                            text: qsTr("On %1. ").arg(listen.model.address) + listen.model.text
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignTop
                            color: Style.dim
                        }
                    }
                }
            }
        }

        TuiText {
            visible: view.showCommands
            Layout.fillWidth: true
            text: "$ " + wifi.command + "    $ " + traffic.command
            color: Style.cyan
        }
    }
}
