import QtQuick
import QtQuick.Controls
import SmartCare

/**
 * Clean, honest placeholder page for modules scheduled in Phases 2–5.
 * Ensures all 14 top navigation items work seamlessly with consistent design,
 * accurate phase status, and zero fake data or dead buttons.
 */
Flickable {
    id: root
    property var pageInfo: ({})
    readonly property bool isAuthorized: !pageInfo.id || accessControl.canAccessPage(pageInfo.id)

    contentWidth: width
    contentHeight: contentCol.implicitHeight + 56
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    ScrollBar.vertical: ScrollBar {
        policy: ScrollBar.AsNeeded
    }

    Column {
        id: contentCol
        anchors.horizontalCenter: parent.horizontalCenter
        y: 24
        width: Math.min(parent.width - 48, Theme.contentMaxWidth)
        spacing: 20

        // Top Breadcrumb & Back button
        Row {
            width: parent.width
            spacing: 12

            Rectangle {
                height: 36
                width: backRow.implicitWidth + 24
                radius: Theme.radiusSm
                color: backMouse.containsMouse ? Theme.bgSubtle : Theme.white
                border.width: 1
                border.color: Theme.borderStrong

                Row {
                    id: backRow
                    anchors.centerIn: parent
                    spacing: 6

                    AppIcon {
                        width: 16
                        height: 16
                        name: "arrowLeft"
                        color: Theme.textSecondary
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: navManager.canGoBack ? "Back" : "Dashboard"
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        font.weight: Font.DemiBold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                MouseArea {
                    id: backMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (navManager.canGoBack) navManager.goBack()
                        else navManager.navigateTo("dashboard")
                    }
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "SmartCare  /  " + (root.pageInfo.groupLabel || "Module") + "  /  " + (root.pageInfo.title || "")
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
        }

        // Defense-in-depth RBAC guard (in addition to hidden nav & NavigationManager check)
        Rectangle {
            visible: !root.isAuthorized
            width: parent.width
            height: restrictedCol.implicitHeight + 64
            radius: Theme.radiusXl
            color: Theme.white
            border.width: 1
            border.color: "#FECACA"

            Column {
                id: restrictedCol
                anchors.centerIn: parent
                width: Math.min(parent.width - 64, 460)
                spacing: 12

                Rectangle {
                    width: 56
                    height: 56
                    radius: 28
                    color: Theme.dangerBg
                    border.width: 1
                    border.color: "#FECACA"
                    anchors.horizontalCenter: parent.horizontalCenter

                    AppIcon {
                        anchors.centerIn: parent
                        width: 26
                        height: 26
                        name: "shield"
                        color: Theme.danger
                    }
                }

                Text {
                    text: "Access Restricted"
                    color: Theme.navyDeep
                    font.family: Theme.fontFamily
                    font.pixelSize: 22
                    font.weight: Font.Bold
                    horizontalAlignment: Text.AlignHCenter
                    width: parent.width
                }

                Text {
                    text: "Your role (" + accessControl.currentRole + ") does not have permission to open "
                          + (root.pageInfo.title || "this module") + "."
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textBase
                    horizontalAlignment: Text.AlignHCenter
                    width: parent.width
                    wrapMode: Text.WordWrap
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    height: 40
                    width: 200
                    radius: Theme.radiusSm
                    color: backDashMouse.containsMouse ? Theme.tealDark : Theme.teal

                    Text {
                        anchors.centerIn: parent
                        text: "Return to Dashboard"
                        color: Theme.white
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textBase
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: backDashMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: navManager.navigateTo("dashboard")
                    }
                }
            }
        }

        // Module Header Card
        Rectangle {
            visible: root.isAuthorized
            width: parent.width
            height: headerRow.implicitHeight + 52
            radius: Theme.radiusXl
            color: Theme.white
            border.width: 1
            border.color: Theme.border

            Row {
                id: headerRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 26
                spacing: 20

                Rectangle {
                    width: 62
                    height: 62
                    radius: Theme.radiusLg
                    color: Theme.mintSoft
                    border.width: 1
                    border.color: Theme.mintBorder
                    anchors.verticalCenter: parent.verticalCenter

                    AppIcon {
                        anchors.centerIn: parent
                        width: 30
                        height: 30
                        name: root.pageInfo.icon || "dashboard"
                        color: Theme.tealDark
                    }
                }

                Column {
                    width: parent.width - 82 - phaseBadge.width - 20
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    Text {
                        text: root.pageInfo.title || "Module"
                        color: Theme.navyDeep
                        font.family: Theme.fontFamily
                        font.pixelSize: 24
                        font.weight: Font.Bold
                    }

                    Text {
                        text: root.pageInfo.subtitle || ""
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textBase
                        width: parent.width
                        wrapMode: Text.WordWrap
                        lineHeight: 1.35
                    }
                }

                StatusBadge {
                    id: phaseBadge
                    text: "Scheduled · " + (root.pageInfo.phase || "Later Phase")
                    variant: "info"
                    showDot: true
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }

        // Honest Implementation Status Notice + Planned Scope Checklist
        Row {
            visible: root.isAuthorized
            width: parent.width
            spacing: 16

            // Left: Planned Capabilities
            Rectangle {
                width: (parent.width - 16) * 0.62
                height: planCol.implicitHeight + 48
                radius: Theme.radiusLg
                color: Theme.white
                border.width: 1
                border.color: Theme.border

                Column {
                    id: planCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 24
                    spacing: 14

                    Text {
                        text: "Planned Module Capabilities"
                        color: Theme.navyDeep
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textLg
                        font.weight: Font.Bold
                    }

                    Column {
                        width: parent.width
                        spacing: 10

                        Repeater {
                            model: root.pageInfo.plannedFeatures || []

                            delegate: Rectangle {
                                width: parent.width
                                height: featTxt.implicitHeight + 22
                                radius: Theme.radiusSm
                                color: Theme.bgPage
                                border.width: 1
                                border.color: Theme.border

                                Row {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.margins: 12
                                    spacing: 10

                                    Rectangle {
                                        width: 22
                                        height: 22
                                        radius: 11
                                        color: Theme.mintSoft
                                        border.width: 1
                                        border.color: Theme.mintBorder
                                        anchors.verticalCenter: parent.verticalCenter

                                        AppIcon {
                                            anchors.centerIn: parent
                                            width: 12
                                            height: 12
                                            name: "check"
                                            color: Theme.tealDark
                                        }
                                    }

                                    Text {
                                        id: featTxt
                                        width: parent.width - 34
                                        text: modelData
                                        color: Theme.textPrimary
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.textBase
                                        wrapMode: Text.WordWrap
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Right: Honest Empty State & Quick Actions
            Rectangle {
                width: (parent.width - 16) * 0.38
                height: Math.max(planCol.implicitHeight + 48, statusCol.implicitHeight + 48)
                radius: Theme.radiusLg
                color: Theme.white
                border.width: 1
                border.color: Theme.border

                Column {
                    id: statusCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 24
                    spacing: 14

                    Rectangle {
                        width: 48
                        height: 48
                        radius: 24
                        color: Theme.infoBg
                        border.width: 1
                        border.color: "#BFDBFE"

                        AppIcon {
                            anchors.centerIn: parent
                            width: 22
                            height: 22
                            name: "database"
                            color: Theme.info
                        }
                    }

                    Text {
                        text: "Not Implemented Yet"
                        color: Theme.navyDeep
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textLg
                        font.weight: Font.Bold
                    }

                    Text {
                        text: "This project is currently at Phase 2B (Supabase Auth & RBAC). Full database-backed CRUD, validation, search, and interconnected workflows for "
                              + (root.pageInfo.title || "this module")
                              + " will be built in " + (root.pageInfo.phase || "a future phase") + "."
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textBase
                        width: parent.width
                        wrapMode: Text.WordWrap
                        lineHeight: 1.4
                    }

                    Rectangle {
                        width: parent.width
                        height: 1
                        color: Theme.border
                    }

                    Rectangle {
                        width: parent.width
                        height: 40
                        radius: Theme.radiusSm
                        color: dashMouse.containsMouse ? Theme.tealDark : Theme.teal

                        Text {
                            anchors.centerIn: parent
                            text: "Return to Dashboard"
                            color: Theme.white
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textBase
                            font.weight: Font.DemiBold
                        }

                        MouseArea {
                            id: dashMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: navManager.navigateTo("dashboard")
                        }
                    }

                    Rectangle {
                        width: parent.width
                        height: 38
                        radius: Theme.radiusSm
                        color: connMouse.containsMouse ? Theme.mintSoft : Theme.white
                        border.width: 1
                        border.color: Theme.teal

                        Text {
                            anchors.centerIn: parent
                            text: "Check Supabase Status"
                            color: Theme.tealDark
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textBase
                            font.weight: Font.DemiBold
                        }

                        MouseArea {
                            id: connMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: supabaseClient.checkConnection()
                        }
                    }
                }
            }
        }
    }
}
