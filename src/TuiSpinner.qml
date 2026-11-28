import QtQuick

// A braille spinner, the terminal way of saying "working".
TuiText {
    id: spinner
    property bool running: false
    property int frame: 0
    readonly property var frames: ["⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"]

    text: running ? frames[frame] : ""
    color: Style.accent

    Timer {
        interval: 80
        repeat: true
        running: spinner.running && spinner.visible
        onTriggered: spinner.frame = (spinner.frame + 1) % spinner.frames.length
    }
}
