import QtQuick
import SmartCare

/**
 * Reusable KPI card for the SmartCare dashboard.
 * In Phase 1 (before Supabase connects in Phase 2), values honestly display "--"
 * with a clear status caption instead of hardcoded fake hospital statistics.
 */
Rectangle {
    id: root
    property string label: "Metric"
    property string valueText: "--"
    property string caption: "Awaiting Supabase (Phase 2)"
    property string iconName: "dashboard"
    property color accentColor: Theme.teal
    property string badgeText: "Offline"
    property string badgeVariant: "neutral"
    property bool clickable: false

    signal clicked()

    implicitHeight: 132
    radius: Theme.radiusLg
    color: Theme.bgCard
    border.width: 1
    border.color: hoverArea.containsMouse && root.clickable ? accentColor : Theme.border

    // Subtle lift glow on hover
    Behavior on border.color { ColorAnimation { duration: Theme.animFast } }
    scale: hoverArea.pressed && root.clickable ? 0.99 : 1.0
    Behavior on scale { NumberAnimation { duration: 100 } }

    // Soft top accent bar
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 3
        radius: Theme.radiusLg
        color: hoverArea.containsMouse && root.clickable ? root.accentColor : "transparent"
        Behavior on color { ColorAnimation { duration: Theme.animFast } }
    }

    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10

        Row {
            width: parent.width
            spacing: 10

            Rectangle {
                width: 38
                height: 38
                radius: Theme.radiusMd
                color: Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.11)

                AppIcon {
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    name: root.iconName
                    color: root.accentColor
                }
            }

            Item {
                width: Math.max(0, parent.width - 48 - statusPill.width - 10)
                height: 1
            }

            StatusBadge {
                id: statusPill
                text: root.badgeText
                variant: root.badgeVariant
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Column {
            width: parent.width
            spacing: 3

            Text {
                text: root.valueText
                color: Theme.navyDeep
                font.family: Theme.fontFamily
                font.pixelSize: 26
                font.weight: Font.Bold
            }

            Text {
                text: root.label
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                font.weight: Font.DemiBold
                elide: Text.ElideRight
                width: parent.width
            }

            Text {
                text: root.caption
                color: Theme.textLight
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textXs
                elide: Text.ElideRight
                width: parent.width
            }
        }
    }

    MouseArea {
        id: hoverArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.clickable ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: {
            if (root.clickable) root.clicked()
        }
    }
}
