import QtQuick
import QtQuick.Shapes

// The router in the middle and every device around it, joined by dashed
// lines in the color of its risk, the way a TUI would draw a topology.
Item {
    id: map
    property int selected: 0
    signal picked(int index)

    readonly property int count: scanner.devices.count
    readonly property real cx: width / 2
    readonly property real cy: height / 2

    function slot(index) {
        // Index 0 is the router (the model sorts it first) and sits in the
        // middle. Beyond ten devices, neighbours alternate between an inner
        // and an outer ring so their labels don't collide.
        if (index === 0)
            return { x: cx, y: cy }
        const others = Math.max(1, count - 1)
        const angle = ((index - 1) / others) * Math.PI * 2 - Math.PI / 2
        const outer = others <= 10 || (index - 1) % 2 === 1
        const rx = (outer ? 0.5 : 0.3) * (width - nodeWidth)
        const ry = (outer ? 0.5 : 0.28) * (height - Style.ch * 2.5)
        return { x: cx + Math.cos(angle) * rx, y: cy + Math.sin(angle) * ry }
    }
    readonly property real nodeWidth: Style.cw * 15

    Repeater {
        model: scanner.devices
        delegate: Shape {
            id: link
            required property var model
            required property int index
            readonly property var at: map.slot(index)
            visible: index > 0
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeWidth: link.index === map.selected ? 2 : 1
                strokeColor: link.index === map.selected ? Style.accent
                           : link.model.risk === "high" || link.model.risk === "medium"
                             ? Style.riskColor(link.model.risk) : Style.muted
                strokeStyle: ShapePath.DashLine
                dashPattern: [2, 3]
                fillColor: "transparent"
                startX: map.cx
                startY: map.cy
                PathLine { x: link.at.x; y: link.at.y }
            }
        }
    }

    Repeater {
        model: scanner.devices
        delegate: Rectangle {
            id: node
            required property var model
            required property int index
            readonly property var at: map.slot(index)
            readonly property bool isSelected: index === map.selected
            x: Math.round(at.x - width / 2)
            y: Math.round(at.y - height / 2)
            width: Math.min(map.nodeWidth, Math.max(label.implicitWidth, address.implicitWidth) + Style.cw * 2)
            z: isSelected ? 2 : 1
            height: Style.ch * 2 + 4
            color: isSelected ? Style.selection : Style.bg
            border.width: 1
            border.color: isSelected ? Style.accent
                        : model.risk === "high" || model.risk === "medium" ? Style.riskColor(model.risk) : Style.muted
            radius: Style.radius

            Column {
                anchors.centerIn: parent
                width: parent.width - Style.cw
                TuiText {
                    id: label
                    width: parent.width
                    height: Style.ch
                    horizontalAlignment: Text.AlignHCenter
                    text: (node.model.isGateway ? "⌂ " : node.model.isSelf ? "● " : "")
                          + (node.model.isNew ? "✦ " : "") + node.model.label
                    color: node.isSelected ? Style.accent : Style.fg
                    font.bold: node.isSelected
                }
                TuiText {
                    id: address
                    width: parent.width
                    height: Style.ch
                    horizontalAlignment: Text.AlignHCenter
                    text: node.model.ip
                    color: Style.muted
                    font.pixelSize: Style.size - 2
                }
            }
            MouseArea {
                anchors.fill: parent
                onClicked: map.picked(node.index)
            }
        }
    }
}
