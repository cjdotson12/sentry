import QtQuick
import QtQuick.Layouts

// The start screen: two goals to pick from, the last scan, and which tools
// are installed.
Item {
    id: home
    property bool current: false
    property int selected: 0
    signal open(int view, bool startScan)

    readonly property string mode: qsTr("HOME")
    readonly property var hints: [["↑↓", qsTr("choose")], ["Enter", qsTr("open")], ["Space", qsTr("scan now")],
                                  ["?", qsTr("keys")], ["q", qsTr("quit")]]

    function moveBy(step) { selected = Math.max(0, Math.min(1, selected + step)) }
    function primary() { open(1, true) }
    function activate() { open(selected + 1, false) }

    readonly property string lastScanText: {
        translator.language // re-format when the language changes
        const last = history.last
        if (!last.time)
            return qsTr("No scans yet.")
        const when = last.time.toLocaleString(Qt.locale(), Locale.ShortFormat)
        const devices = qsTr("%n devices", "", last.deviceCount)
        return last.newCount > 0 ? qsTr("Last scan %1: %2, %3 new.").arg(when).arg(devices).arg(last.newCount)
                                 : qsTr("Last scan %1: %2.").arg(when).arg(devices)
    }

    Shortcut { enabled: home.current && !win.modal; sequences: ["J", "Down", "Tab"]; onActivated: home.moveBy(1) }
    Shortcut { enabled: home.current && !win.modal; sequences: ["K", "Up", "Shift+Tab", "Backtab"]; onActivated: home.moveBy(-1) }
    Shortcut { enabled: home.current && !win.modal; sequences: ["Return", "Enter"]; onActivated: home.activate() }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Style.cw * 2
        spacing: Style.ch

        Column {
            Layout.fillWidth: true
            spacing: 0
            Repeater {
                // The name in box-drawing letters, the one decorative touch.
                model: ["┌─┐┌─┐┌┐┌┌┬┐┬─┐┬ ┬", "└─┐├┤ │││ │ ├┬┘└┬┘", "└─┘└─┘┘└┘ ┴ ┴└─ ┴ "]
                TuiText {
                    required property string modelData
                    text: modelData
                    color: Style.accent
                    font.pixelSize: Style.size + 4
                    height: Math.round(Style.ch * 1.1)
                }
            }
            TuiText {
                topPadding: Style.ch / 2
                text: qsTr("See what's on your network and what this machine is talking to.")
                color: Style.dim
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: false
            Layout.preferredHeight: Style.ch * 6
            spacing: Style.cw * 2

            Repeater {
                model: [
                    { key: "2", title: qsTr(" Scan my network "),
                      body: scanner.subnet !== ""
                            ? qsTr("Find every device on %1 and what each one exposes.").arg(scanner.subnet)
                            : qsTr("Find every device on your network and what each one exposes."),
                      foot: home.lastScanText },
                    { key: "3", title: qsTr(" Wi-Fi & traffic "),
                      body: qsTr("How safe the Wi-Fi networks around you are, and who this machine is talking to."),
                      foot: wifi.current.ssid ? qsTr("Connected to %1.").arg(wifi.current.ssid)
                                              : qsTr("Opens a live view; nothing is sent anywhere.") }
                ]
                TuiPane {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: modelData.title
                    hint: modelData.key
                    active: home.selected === index
                    padding: Style.cw * 2
                    onClicked: { home.selected = index; home.activate() }

                    Column {
                        anchors.fill: parent
                        spacing: Style.ch / 2
                        TuiText {
                            width: parent.width
                            text: modelData.body
                            wrapMode: Text.WordWrap
                            elide: Text.ElideNone
                            color: Style.fg
                        }
                        TuiText { width: parent.width; text: modelData.foot; color: Style.muted }
                    }
                }
            }
        }

        TuiPane {
            Layout.fillWidth: true
            Layout.preferredHeight: Style.ch * (tools.tools.length + 3)
            title: qsTr(" Tools ")
            hint: tools.missingPackages.length > 0 ? qsTr("i installs what's missing") : qsTr("all installed")

            Column {
                anchors.fill: parent
                Repeater {
                    model: tools.tools
                    Row {
                        required property var modelData
                        height: Style.ch
                        spacing: Style.cw
                        TuiText {
                            height: Style.ch
                            text: modelData.installed ? "✓" : "✗"
                            color: modelData.installed ? Style.green : Style.red
                            font.bold: true
                        }
                        TuiText { height: Style.ch; width: Style.cw * 8; text: modelData.name; color: Style.bright }
                        TuiText {
                            height: Style.ch
                            text: modelData.installed ? modelData.purpose
                                                      : qsTr("%1 (missing: package %2)")
                                                            .arg(modelData.purpose)
                                                            .arg(modelData.package)
                            color: modelData.installed ? Style.dim : Style.yellow
                        }
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }

        TuiText {
            Layout.fillWidth: true
            text: qsTr("Only scan networks you own or have permission to test. Sentry only scans networks this machine is on.")
            color: Style.muted
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
        }
    }
}
