import QtQuick
import QtQuick.Controls
import SmartCare

/**
 * Horizontal top navigation bar shown on every authenticated SmartCare page.
 * NO left sidebar is used anywhere in the application.
 *
 * Responsive behavior:
 * - Wide screens (>= 1560px): displays all 14 module links directly in one row.
 * - Standard screens (< 1560px): displays the 5 primary modules plus 3 grouped
 *   dropdown menus (Clinical, Operations, Admin) covering all 14 pages cleanly.
 */
Rectangle {
    id: root
    height: Theme.topNavHeight
    color: Theme.navyDeep

    signal signOutRequested()

    readonly property bool showExpandedNav: width >= 1560

    // Bottom subtle teal hairline border
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Theme.teal }
            GradientStop { position: 0.5; color: Theme.tealBright }
            GradientStop { position: 1.0; color: Theme.navyLight }
        }
    }

    Item {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20

        // 1) SmartCare Brand Logo (Left)
        Row {
            id: brandArea
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            AppIcon {
                width: 34
                height: 34
                name: "logo"
                color: Theme.tealBright
                anchors.verticalCenter: parent.verticalCenter
            }

            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: -2

                Text {
                    text: "SmartCare"
                    color: Theme.white
                    font.family: Theme.fontFamily
                    font.pixelSize: 17
                    font.weight: Font.Bold
                }

                Text {
                    text: "Hospital Suite"
                    color: Theme.mintBorder
                    font.family: Theme.fontFamily
                    font.pixelSize: 10
                    font.letterSpacing: 0.6
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: navManager.navigateTo("dashboard")
            }
        }

        // 2) Center Horizontal Navigation (NO left sidebar)
        Row {
            id: navRow
            anchors.left: brandArea.right
            anchors.leftMargin: 24
            anchors.verticalCenter: parent.verticalCenter
            spacing: root.showExpandedNav ? 2 : 4

            // Wide mode: show all 14 pages directly in one horizontal bar
            Repeater {
                model: root.showExpandedNav ? navManager.allPages : navManager.primaryPages

                delegate: Item {
                    id: navItem
                    readonly property bool isActive: navManager.currentPageId === modelData.id
                    width: navBtnRow.implicitWidth + (root.showExpandedNav ? 14 : 20)
                    height: 38

                    Rectangle {
                        anchors.fill: parent
                        radius: Theme.radiusSm
                        color: navItem.isActive
                            ? Qt.rgba(20/255, 184/255, 166/255, 0.22)
                            : (navMouse.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent")
                        Behavior on color { ColorAnimation { duration: Theme.animFast } }
                    }

                    // Active underline indicator
                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: navItem.isActive ? parent.width - 14 : 0
                        height: 2.5
                        radius: 2
                        color: Theme.tealGlow
                        Behavior on width { NumberAnimation { duration: Theme.animNormal; easing.type: Easing.OutCubic } }
                    }

                    Row {
                        id: navBtnRow
                        anchors.centerIn: parent
                        spacing: 6

                        AppIcon {
                            width: 15
                            height: 15
                            name: modelData.icon
                            color: navItem.isActive ? Theme.mint : Theme.textOnDarkMuted
                            anchors.verticalCenter: parent.verticalCenter
                            visible: !root.showExpandedNav
                        }

                        Text {
                            text: modelData.shortLabel
                            color: navItem.isActive ? Theme.white : Theme.textOnDarkMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: root.showExpandedNav ? Theme.textXs : Theme.textBase
                            font.weight: navItem.isActive ? Font.DemiBold : Font.Normal
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    MouseArea {
                        id: navMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: navManager.navigateTo(modelData.id)
                    }
                }
            }

            // Standard mode: grouped dropdown menus for Clinical, Operations, Admin
            Repeater {
                model: root.showExpandedNav ? [] : navManager.groupedMenus

                delegate: Item {
                    id: groupBtn
                    readonly property bool groupActive: navManager.isGroupActive(modelData.id)
                    width: groupRow.implicitWidth + 20
                    height: 38

                    Rectangle {
                        anchors.fill: parent
                        radius: Theme.radiusSm
                        color: groupBtn.groupActive || groupMenu.opened
                            ? Qt.rgba(20/255, 184/255, 166/255, 0.22)
                            : (groupMouse.containsMouse ? Qt.rgba(1, 1, 1, 0.08) : "transparent")
                        Behavior on color { ColorAnimation { duration: Theme.animFast } }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: groupBtn.groupActive ? parent.width - 14 : 0
                        height: 2.5
                        radius: 2
                        color: Theme.tealGlow
                        Behavior on width { NumberAnimation { duration: Theme.animNormal; easing.type: Easing.OutCubic } }
                    }

                    Row {
                        id: groupRow
                        anchors.centerIn: parent
                        spacing: 5

                        Text {
                            text: modelData.label
                            color: groupBtn.groupActive ? Theme.white : Theme.textOnDarkMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textBase
                            font.weight: groupBtn.groupActive ? Font.DemiBold : Font.Normal
                            anchors.verticalCenter: parent.verticalCenter
                        }

                        AppIcon {
                            width: 13
                            height: 13
                            name: "chevronDown"
                            color: groupBtn.groupActive ? Theme.mint : Theme.textOnDarkMuted
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    MouseArea {
                        id: groupMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (groupMenu.opened) groupMenu.close()
                            else groupMenu.open()
                        }
                    }

                    Popup {
                        id: groupMenu
                        y: parent.height + 8
                        x: 0
                        width: 240
                        padding: 6
                        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                        background: Rectangle {
                            radius: Theme.radiusMd
                            color: Theme.white
                            border.width: 1
                            border.color: Theme.border
                        }

                        contentItem: Column {
                            spacing: 2

                            Repeater {
                                model: modelData.items

                                delegate: Rectangle {
                                    readonly property bool itemActive: navManager.currentPageId === modelData.id
                                    width: groupMenu.width - 12
                                    height: 46
                                    radius: Theme.radiusSm
                                    color: itemActive
                                        ? Theme.mintSoft
                                        : (dropItemMouse.containsMouse ? Theme.bgPage : "transparent")

                                    Row {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        spacing: 10

                                        AppIcon {
                                            width: 17
                                            height: 17
                                            name: modelData.icon
                                            color: itemActive ? Theme.tealDark : Theme.textMuted
                                            anchors.verticalCenter: parent.verticalCenter
                                        }

                                        Column {
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: parent.width - 34
                                            spacing: 1

                                            Text {
                                                text: modelData.shortLabel
                                                color: itemActive ? Theme.tealDark : Theme.textPrimary
                                                font.family: Theme.fontFamily
                                                font.pixelSize: Theme.textBase
                                                font.weight: itemActive ? Font.DemiBold : Font.Medium
                                            }

                                            Text {
                                                text: modelData.phase
                                                color: Theme.textLight
                                                font.family: Theme.fontFamily
                                                font.pixelSize: 10
                                            }
                                        }
                                    }

                                    MouseArea {
                                        id: dropItemMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            groupMenu.close()
                                            navManager.navigateTo(modelData.id)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // 3) Right Utility Cluster: Preview Chip, Notifications, User Profile
        Row {
            id: rightCluster
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            // Live database status chip (hidden on very compact widths)
            Rectangle {
                visible: root.width >= 1180
                height: 28
                width: dbChipRow.implicitWidth + 18
                radius: Theme.radiusPill
                color: supabaseClient.isConnected
                    ? Qt.rgba(16/255, 185/255, 129/255, 0.18)
                    : (supabaseClient.isBusy
                        ? Qt.rgba(59/255, 130/255, 246/255, 0.20)
                        : (supabaseClient.isReachable
                            ? Qt.rgba(20/255, 184/255, 166/255, 0.18)
                            : (supabaseClient.connectionState === "Connection Failed"
                                ? Qt.rgba(239/255, 68/255, 68/255, 0.20)
                                : Qt.rgba(245/255, 158/255, 11/255, 0.16))))
                border.width: 1
                border.color: supabaseClient.isConnected
                    ? Qt.rgba(52/255, 211/255, 153/255, 0.45)
                    : (supabaseClient.isBusy
                        ? Qt.rgba(96/255, 165/255, 250/255, 0.45)
                        : (supabaseClient.isReachable
                            ? Qt.rgba(45/255, 212/255, 191/255, 0.45)
                            : (supabaseClient.connectionState === "Connection Failed"
                                ? Qt.rgba(248/255, 113/255, 113/255, 0.45)
                                : Qt.rgba(251/255, 191/255, 36/255, 0.40))))
                anchors.verticalCenter: parent.verticalCenter

                Row {
                    id: dbChipRow
                    anchors.centerIn: parent
                    spacing: 6

                    Rectangle {
                        width: 7
                        height: 7
                        radius: 4
                        color: supabaseClient.isConnected
                            ? "#34D399"
                            : (supabaseClient.isBusy
                                ? "#60A5FA"
                                : (supabaseClient.isReachable
                                    ? "#2DD4BF"
                                    : (supabaseClient.connectionState === "Connection Failed"
                                        ? "#F87171"
                                        : "#FBBF24")))
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: "DB · " + supabaseClient.connectionState
                        color: supabaseClient.isConnected
                            ? "#D1FAE5"
                            : (supabaseClient.connectionState === "Connection Failed"
                                ? "#FEE2E2"
                                : "#FEF3C7")
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    enabled: !supabaseClient.isBusy
                    cursorShape: Qt.PointingHandCursor
                    onClicked: supabaseClient.checkConnection()
                }
            }

            // Notification Bell Button
            Item {
                width: 38
                height: 38
                anchors.verticalCenter: parent.verticalCenter

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.radiusSm
                    color: bellPopup.opened || bellMouse.containsMouse
                        ? Qt.rgba(1, 1, 1, 0.12)
                        : Qt.rgba(1, 1, 1, 0.05)
                }

                AppIcon {
                    anchors.centerIn: parent
                    width: 19
                    height: 19
                    name: "bell"
                    color: Theme.textOnDark
                }

                // Unread dot count badge
                Rectangle {
                    visible: appController.unreadNotificationCount > 0
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.topMargin: 4
                    anchors.rightMargin: 4
                    width: Math.max(16, badgeNum.implicitWidth + 6)
                    height: 16
                    radius: 8
                    color: Theme.tealBright
                    border.width: 1.5
                    border.color: Theme.navyDeep

                    Text {
                        id: badgeNum
                        anchors.centerIn: parent
                        text: appController.unreadNotificationCount
                        color: Theme.navyDeep
                        font.family: Theme.fontFamily
                        font.pixelSize: 9
                        font.weight: Font.Bold
                    }
                }

                MouseArea {
                    id: bellMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (bellPopup.opened) bellPopup.close()
                        else bellPopup.open()
                    }
                }

                Popup {
                    id: bellPopup
                    y: parent.height + 10
                    x: parent.width - width
                    width: 340
                    padding: 0
                    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                    background: Rectangle {
                        radius: Theme.radiusMd
                        color: Theme.white
                        border.width: 1
                        border.color: Theme.border
                    }

                    contentItem: Column {
                        width: bellPopup.width
                        spacing: 0

                        Item {
                            width: parent.width
                            height: 46

                            Text {
                                anchors.left: parent.left
                                anchors.leftMargin: 16
                                anchors.verticalCenter: parent.verticalCenter
                                text: "Notifications"
                                color: Theme.navyDeep
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textMd
                                font.weight: Font.Bold
                            }

                            Text {
                                anchors.right: parent.right
                                anchors.rightMargin: 16
                                anchors.verticalCenter: parent.verticalCenter
                                text: "Mark all read"
                                color: Theme.teal
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                font.weight: Font.DemiBold
                                visible: appController.unreadNotificationCount > 0

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: appController.markAllNotificationsRead()
                                }
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: Theme.border }

                        Column {
                            width: parent.width
                            padding: 8
                            spacing: 6

                            Repeater {
                                model: appController.notifications

                                delegate: Rectangle {
                                    width: parent.width - 16
                                    height: noteCol.implicitHeight + 16
                                    radius: Theme.radiusSm
                                    color: modelData.unread ? Theme.mintSoft : Theme.bgPage

                                    Column {
                                        id: noteCol
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        anchors.margins: 8
                                        spacing: 3

                                        Row {
                                            width: parent.width
                                            spacing: 6

                                            Text {
                                                text: modelData.title
                                                color: Theme.navyDeep
                                                font.family: Theme.fontFamily
                                                font.pixelSize: Theme.textSm
                                                font.weight: Font.DemiBold
                                                width: parent.width - 58
                                                elide: Text.ElideRight
                                            }

                                            Text {
                                                text: modelData.time
                                                color: Theme.textLight
                                                font.family: Theme.fontFamily
                                                font.pixelSize: 10
                                                width: 52
                                                horizontalAlignment: Text.AlignRight
                                            }
                                        }

                                        Text {
                                            text: modelData.message
                                            color: Theme.textMuted
                                            font.family: Theme.fontFamily
                                            font.pixelSize: Theme.textXs
                                            width: parent.width
                                            wrapMode: Text.WordWrap
                                            lineHeight: 1.3
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // User Profile & Logout Menu
            Item {
                width: profileRow.implicitWidth + 16
                height: 40
                anchors.verticalCenter: parent.verticalCenter

                Rectangle {
                    anchors.fill: parent
                    radius: Theme.radiusSm
                    color: profilePopup.opened || profileMouse.containsMouse
                        ? Qt.rgba(1, 1, 1, 0.12)
                        : Qt.rgba(1, 1, 1, 0.05)
                }

                Row {
                    id: profileRow
                    anchors.centerIn: parent
                    spacing: 8

                    Rectangle {
                        width: 28
                        height: 28
                        radius: 14
                        color: Theme.teal
                        anchors.verticalCenter: parent.verticalCenter

                        Text {
                            anchors.centerIn: parent
                            text: appController.currentUserRole.length > 0
                                ? appController.currentUserRole.charAt(0).toUpperCase()
                                : "U"
                            color: Theme.white
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.Bold
                        }
                    }

                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.width >= 1080
                        spacing: -1

                        Text {
                            text: appController.currentUserName
                            color: Theme.white
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.DemiBold
                            maximumLineCount: 1
                        }

                        Text {
                            text: appController.currentUserRole
                            color: Theme.mintBorder
                            font.family: Theme.fontFamily
                            font.pixelSize: 10
                        }
                    }

                    AppIcon {
                        width: 13
                        height: 13
                        name: "chevronDown"
                        color: Theme.textOnDarkMuted
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                MouseArea {
                    id: profileMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (profilePopup.opened) profilePopup.close()
                        else profilePopup.open()
                    }
                }

                Popup {
                    id: profilePopup
                    y: parent.height + 10
                    x: parent.width - width
                    width: 250
                    padding: 8
                    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

                    background: Rectangle {
                        radius: Theme.radiusMd
                        color: Theme.white
                        border.width: 1
                        border.color: Theme.border
                    }

                    contentItem: Column {
                        spacing: 6

                        Column {
                            width: parent.width
                            padding: 8
                            spacing: 2

                            Text {
                                text: appController.currentUserName
                                color: Theme.navyDeep
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textBase
                                font.weight: Font.Bold
                            }

                            Text {
                                text: appController.currentUserEmail
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                            }

                            StatusBadge {
                                text: appController.isRealAuth
                                    ? (appController.currentUserRole + " · Supabase Auth")
                                    : (appController.currentUserRole + " · UI Preview")
                                variant: appController.isRealAuth ? "success" : "warning"
                                showDot: true
                            }

                            Text {
                                text: "Allowed modules: " + accessControl.allowedPageCount + " / 14"
                                color: Theme.textLight
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                topPadding: 4
                            }

                            Text {
                                text: accessControl.permissionSummary
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                width: parent.width - 16
                                wrapMode: Text.WordWrap
                                lineHeight: 1.25
                            }
                        }

                        Rectangle { width: parent.width; height: 1; color: Theme.border }

                        Rectangle {
                            width: parent.width
                            height: 38
                            radius: Theme.radiusSm
                            color: checkDbMouse.containsMouse ? Theme.bgPage : "transparent"

                            Row {
                                anchors.left: parent.left
                                anchors.leftMargin: 10
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 10

                                AppIcon {
                                    width: 16
                                    height: 16
                                    name: "database"
                                    color: Theme.teal
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                Text {
                                    text: "Check Database Status"
                                    color: Theme.textPrimary
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.textBase
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }

                            MouseArea {
                                id: checkDbMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    profilePopup.close()
                                    supabaseClient.checkConnection()
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 38
                            radius: Theme.radiusSm
                            color: logoutMouse.containsMouse ? Theme.dangerBg : "transparent"

                            Row {
                                anchors.left: parent.left
                                anchors.leftMargin: 10
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 10

                                AppIcon {
                                    width: 16
                                    height: 16
                                    name: "logout"
                                    color: Theme.danger
                                    anchors.verticalCenter: parent.verticalCenter
                                }

                                Text {
                                    text: "Sign Out"
                                    color: Theme.dangerText
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.textBase
                                    font.weight: Font.DemiBold
                                    anchors.verticalCenter: parent.verticalCenter
                                }
                            }

                            MouseArea {
                                id: logoutMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    profilePopup.close()
                                    root.signOutRequested()
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
