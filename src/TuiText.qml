import QtQuick

// Text in the TUI font. Plain text only: device names and SSIDs come from the
// network and must never be read as markup.
Text {
    font.family: Style.mono
    font.pixelSize: Style.size
    color: Style.fg
    textFormat: Text.PlainText
    elide: Text.ElideRight
    verticalAlignment: Text.AlignVCenter
}
