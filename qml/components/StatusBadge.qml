import QtQuick
import SmartCare

/**
 * Reusable pill status badge with semantic variants:
 * "teal", "success", "warning", "danger", "info", "neutral", "navy".
 */
Rectangle {
    id: root
    property string text: ""
    property string variant: "neutral"
    property bool showDot: false

    implicitWidth: contentRow.implicitWidth + 18
    implicitHeight: 24
    radius: Theme.radiusPill

    color: {
        switch (variant) {
        case "teal": return Theme.mintSoft
        case "success": return Theme.successBg
        case "warning": return Theme.warningBg
        case "danger": return Theme.dangerBg
        case "info": return Theme.infoBg
        case "navy": return "#E0E7F1"
        default: return Theme.bgSubtle
        }
    }

    border.width: 1
    border.color: {
        switch (variant) {
        case "teal": return Theme.mintBorder
        case "success": return "#A7F3D0"
        case "warning": return "#FDE68A"
        case "danger": return "#FECACA"
        case "info": return "#BFDBFE"
        case "navy": return "#CBD5E1"
        default: return Theme.border
        }
    }

    readonly property color fgColor: {
        switch (variant) {
        case "teal": return Theme.tealDark
        case "success": return Theme.successText
        case "warning": return Theme.warningText
        case "danger": return Theme.dangerText
        case "info": return Theme.infoText
        case "navy": return Theme.navy
        default: return Theme.textMuted
        }
    }

    Row {
        id: contentRow
        anchors.centerIn: parent
        spacing: 6

        Rectangle {
            visible: root.showDot
            width: 6
            height: 6
            radius: 3
            anchors.verticalCenter: parent.verticalCenter
            color: root.fgColor
        }

        Text {
            text: root.text
            color: root.fgColor
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
            font.weight: Font.DemiBold
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
