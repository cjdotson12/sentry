import QtQuick

// A severity tag in reverse video: [ RISK ] in red, [ CHECK ] in yellow...
Rectangle {
    id: badge
    property string risk
    property string label: Style.riskLabel(risk)

    visible: label !== ""
    implicitWidth: Math.ceil(Style.cw * 7)
    implicitHeight: Style.ch - 4
    radius: Math.min(2, Style.radius)
    color: Style.riskColor(risk)

    TuiText {
        anchors.centerIn: parent
        text: badge.label
        color: Style.bg
        font.bold: true
        font.pixelSize: Style.size - 2
    }
}
