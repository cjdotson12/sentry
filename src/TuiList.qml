import QtQuick

// A keyboard-driven list: the current row is drawn in the selection color
// with an accent bar, and moveBy() steps through it like j and k in a TUI.
ListView {
    id: list
    property bool active: false

    clip: true
    boundsBehavior: Flickable.StopAtBounds
    keyNavigationEnabled: false
    highlightMoveDuration: 0
    highlightResizeDuration: 0
    highlightFollowsCurrentItem: true
    currentIndex: count > 0 ? 0 : -1

    highlight: Rectangle {
        color: Style.selection
        opacity: list.active ? 1 : 0.55
        Rectangle {
            width: 2
            height: parent.height
            color: list.active ? Style.accent : Style.muted
        }
    }

    function moveBy(step) {
        if (count === 0)
            return
        currentIndex = Math.max(0, Math.min(count - 1, currentIndex + step))
    }

    // A one-cell scroll indicator instead of a scrollbar.
    Rectangle {
        visible: list.contentHeight > list.height
        anchors.right: parent.right
        width: 2
        y: list.visibleArea.yPosition * list.height
        height: Math.max(Style.ch, list.visibleArea.heightRatio * list.height)
        color: Style.muted
    }
}
