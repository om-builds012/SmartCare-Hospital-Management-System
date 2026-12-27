import QtQuick
import QtQuick.Controls
import SmartCare

Button {
    id: btn
    implicitHeight: 36
    leftPadding: 16
    rightPadding: 16
    contentItem: Text {
        text: btn.text
        color: btn.highlighted ? Theme.white : btn.enabled ? Theme.textSecondary : Theme.textLight
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textSm
        font.weight: Font.DemiBold
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radiusSm
        color: btn.highlighted ? Theme.tealDark : btn.hovered && btn.enabled ? Theme.mintSoft : Theme.white
        border.width: btn.visualFocus ? 2 : 1
        border.color: btn.highlighted || btn.visualFocus ? Theme.teal : Theme.borderStrong
    }
}
