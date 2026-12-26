import QtQuick
import QtQuick.Controls
import SmartCare

/**
 * Reusable confirmation modal dialog for destructive or session actions
 * such as Sign Out, Delete, or Discharge (used across later phases too).
 */
Popup {
    id: root
    property string titleText: "Confirm Action"
    property string bodyText: "Are you sure you want to continue?"
    property string confirmLabel: "Confirm"
    property string cancelLabel: "Cancel"
    property bool destructive: false

    signal confirmed()

    modal: true
    focus: true
    anchors.centerIn: Overlay.overlay
    width: 400
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    Overlay.modal: Rectangle {
        color: Qt.rgba(11/255, 31/255, 58/255, 0.45)
    }

    background: Rectangle {
        radius: Theme.radiusLg
        color: Theme.white
        border.color: Theme.border
        border.width: 1
    }

    contentItem: Column {
        width: root.width
        spacing: 0

        Column {
            width: parent.width
            padding: 24
            spacing: 10

            Text {
                text: root.titleText
                color: Theme.navyDeep
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textLg
                font.weight: Font.Bold
                width: parent.width - 48
                wrapMode: Text.WordWrap
            }

            Text {
                text: root.bodyText
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                width: parent.width - 48
                wrapMode: Text.WordWrap
                lineHeight: 1.35
            }
        }

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.border
        }

        Item {
            width: parent.width
            height: 64

            Row {
                anchors.right: parent.right
                anchors.rightMargin: 20
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Rectangle {
                    width: cancelText.implicitWidth + 32
                    height: 36
                    radius: Theme.radiusSm
                    color: cancelMouse.containsMouse ? Theme.bgSubtle : Theme.white
                    border.width: 1
                    border.color: Theme.borderStrong

                    Text {
                        id: cancelText
                        anchors.centerIn: parent
                        text: root.cancelLabel
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textBase
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: cancelMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.close()
                    }
                }

                Rectangle {
                    width: confirmText.implicitWidth + 32
                    height: 36
                    radius: Theme.radiusSm
                    color: root.destructive
                        ? (confirmMouse.containsMouse ? "#DC2626" : Theme.danger)
                        : (confirmMouse.containsMouse ? Theme.tealDark : Theme.teal)

                    Text {
                        id: confirmText
                        anchors.centerIn: parent
                        text: root.confirmLabel
                        color: Theme.white
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textBase
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: confirmMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.close()
                            root.confirmed()
                        }
                    }
                }
            }
        }
    }
}
