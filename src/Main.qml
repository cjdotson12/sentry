import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1180
    height: 760
    minimumWidth: 820
    minimumHeight: 540
    visible: true
    title: "Sentry"
    color: Style.bg

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property int view: 0
    property bool helpVisible: false
    property bool confirmQuit: false
    property bool showCommands: false
    property string toast: ""
    readonly property bool modal: helpVisible || confirmQuit
    readonly property var views: [homeView, networkView, wifiView]
    readonly property Item currentView: views[view]
    readonly property bool typing: networkView.filtering

    function quit() {
        if (scanner.busy)
            confirmQuit = true
        else
            Qt.quit()
    }

    onViewChanged: traffic.active = view === 2

    readonly property bool keys: !modal && !typing
    Shortcut { enabled: win.keys; sequence: "1"; context: Qt.ApplicationShortcut; onActivated: win.view = 0 }
    Shortcut { enabled: win.keys; sequence: "2"; context: Qt.ApplicationShortcut; onActivated: win.view = 1 }
    Shortcut { enabled: win.keys; sequence: "3"; context: Qt.ApplicationShortcut; onActivated: win.view = 2 }
    Shortcut { enabled: !win.typing && !win.confirmQuit; sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { enabled: win.keys; sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: win.quit() }
    Shortcut { enabled: win.keys; sequence: "C"; context: Qt.ApplicationShortcut; onActivated: win.showCommands = !win.showCommands }
    Shortcut { enabled: win.keys; sequence: "Space"; context: Qt.ApplicationShortcut; onActivated: win.currentView.primary() }
    Shortcut {
        enabled: win.keys
        sequence: "I"
        context: Qt.ApplicationShortcut
        onActivated: {
            tools.refresh()
            if (tools.missingPackages.length === 0)
                win.toast = qsTr("Every tool sentry needs is installed.")
            else if (tools.installMissing())
                win.toast = qsTr("Installing %1 in a terminal. Press i again when it's done.").arg(tools.missingPackages.join(", "))
        }
    }
    Shortcut {
        enabled: win.modal
        sequences: ["Escape"]
        context: Qt.ApplicationShortcut
        onActivated: { win.helpVisible = false; win.confirmQuit = false }
    }
    Shortcut { enabled: win.confirmQuit; sequence: "Y"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { enabled: win.confirmQuit; sequence: "N"; context: Qt.ApplicationShortcut; onActivated: win.confirmQuit = false }

    Connections {
        target: tools
        function onError(message) { win.toast = message }
    }
    Connections {
        target: scanner
        function onFinished() { tools.refresh() }
    }

    onActiveChanged: if (active) tools.refresh()

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Tabs across the top, numbered like a terminal multiplexer's windows.
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Style.ch + 6
                color: Style.c.dark_background

                Row {
                    anchors.verticalCenter: parent.verticalCenter
                    x: Style.cw
                    spacing: Style.cw * 2
                    TuiText { text: "◆ sentry"; color: Style.accent; font.bold: true; height: Style.ch }
                    Repeater {
                        model: [qsTr("Home"), qsTr("Network"), qsTr("Wi-Fi & Traffic")]
                        Rectangle {
                            required property string modelData
                            required property int index
                            readonly property bool on: win.view === index
                            height: Style.ch
                            width: tabText.implicitWidth + Style.cw * 2
                            color: on ? Style.selection : "transparent"
                            radius: Style.radius
                            TuiText {
                                id: tabText
                                anchors.centerIn: parent
                                text: (index + 1) + " " + modelData
                                color: parent.on ? Style.bright : Style.dim
                                font.bold: parent.on
                            }
                            MouseArea { anchors.fill: parent; onClicked: win.view = index }
                        }
                    }
                }

                TuiText {
                    anchors.right: parent.right
                    anchors.rightMargin: Style.cw
                    anchors.verticalCenter: parent.verticalCenter
                    text: scanner.subnet !== "" ? scanner.selfAddress + " · " + scanner.interfaceName : qsTr("offline")
                    color: Style.muted
                }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: win.view

                HomeView {
                    id: homeView
                    current: win.view === 0
                    onOpen: (view, startScan) => {
                        win.view = view
                        if (startScan)
                            scanner.scan()
                    }
                }
                NetworkView {
                    id: networkView
                    current: win.view === 1
                    showCommands: win.showCommands
                }
                WifiTrafficView {
                    id: wifiView
                    current: win.view === 2
                    showCommands: win.showCommands
                }
            }

            TuiStatusBar {
                Layout.fillWidth: true
                mode: win.currentView.mode
                working: scanner.busy || wifi.busy
                hints: win.currentView.hints
                message: win.toast !== "" ? win.toast
                       : scanner.error !== "" ? scanner.error
                       : scanner.notice !== "" ? scanner.notice
                       : scanner.busy ? qsTr("Scanning %1…").arg(scanner.subnet)
                       : scanner.state === "done" ? qsTr("Scan finished: %n devices.", "", scanner.deviceCount)
                       : ""
                messageColor: scanner.error !== "" && win.toast === "" ? Style.red
                            : scanner.notice !== "" && win.toast === "" ? Style.yellow : Style.dim
            }
        }

        Timer {
            running: win.toast !== ""
            interval: 6000
            onTriggered: win.toast = ""
        }

        TuiHelpOverlay {
            visible: win.helpVisible
        }

        TuiOverlay {
            visible: win.confirmQuit
            title: qsTr(" Quit? ")
            paneHeight: Style.ch * 5
            paneWidth: Style.cw * 56
            TuiText {
                anchors.fill: parent
                text: qsTr("A scan is still running. Quit anyway?   y yes   n no")
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
            }
        }
    }
}
