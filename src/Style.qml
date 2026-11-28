pragma Singleton
import QtQuick

// Shared look for the TUI: the Omarchy palette and monospace font, and a
// character cell that every pane, row, and gap is measured in.
QtObject {
    readonly property var c: theme.colors
    readonly property color accent: theme.accent
    readonly property color onAccent: theme.accentForeground
    readonly property color bg: c.background
    readonly property color surface: c.lighter_background
    readonly property color selection: c.selection
    readonly property color fg: c.foreground
    readonly property color dim: c.dark_foreground
    readonly property color bright: c.bright_foreground
    readonly property color muted: c.muted
    readonly property color red: c.red
    readonly property color yellow: c.yellow
    readonly property color green: c.green
    readonly property color cyan: c.cyan
    readonly property color blue: c.blue
    readonly property color magenta: c.magenta

    readonly property string mono: theme.font
    readonly property int size: 14
    readonly property TextMetrics metrics: TextMetrics {
        font.family: theme.font
        font.pixelSize: 14
        text: "0000000000"
    }
    // One character cell: width from the font, height with terminal-like leading.
    readonly property real cw: Math.max(7, metrics.advanceWidth / 10)
    readonly property int ch: Math.round(size * 1.6)
    readonly property int radius: Math.min(4, theme.radius)

    function riskColor(risk) {
        return risk === "high" ? red : risk === "medium" ? yellow : risk === "low" ? green : muted
    }
    function riskLabel(risk) {
        return risk === "high" ? qsTr("RISK") : risk === "medium" ? qsTr("CHECK")
             : risk === "low" ? qsTr("OK") : risk === "info" ? qsTr("INFO") : ""
    }
    // Four-step signal bars, like a terminal Wi-Fi applet.
    function bars(signal) {
        const steps = ["▂", "▄", "▆", "█"]
        const lit = signal >= 75 ? 4 : signal >= 50 ? 3 : signal >= 30 ? 2 : signal > 0 ? 1 : 0
        let out = ""
        for (let i = 0; i < 4; ++i)
            out += i < lit ? steps[i] : "·"
        return out
    }
    function meter(fraction, width) {
        const filled = Math.round(Math.max(0, Math.min(1, fraction)) * width)
        return "█".repeat(filled) + "░".repeat(width - filled)
    }
}
