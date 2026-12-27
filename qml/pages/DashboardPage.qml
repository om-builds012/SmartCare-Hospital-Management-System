import QtQuick
import QtQuick.Controls
import SmartCare

/**
 * Initial Admin Dashboard layout.
 * Follows the strict honesty rule: before Supabase PostgreSQL connects in Phase 2,
 * all KPI values show "--" with clear "Awaiting Supabase" labels rather than fake numbers.
 */
Flickable {
    id: root
    contentWidth: width
    contentHeight: mainColumn.implicitHeight + 56
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    ScrollBar.vertical: ScrollBar {
        policy: ScrollBar.AsNeeded
    }

    Column {
        id: mainColumn
        anchors.horizontalCenter: parent.horizontalCenter
        y: 24
        width: Math.min(parent.width - 48, Theme.contentMaxWidth)
        spacing: 22

        // 1) Hero Welcome Banner
        Rectangle {
            width: parent.width
            height: bannerRow.implicitHeight + 48
            radius: Theme.radiusXl
            clip: true

            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: Theme.navyDeep }
                GradientStop { position: 0.6; color: Theme.navy }
                GradientStop { position: 1.0; color: "#0E4A5C" }
            }

            // Decorative subtle teal circles
            Rectangle {
                width: 240
                height: 240
                radius: 120
                x: parent.width - 140
                y: -90
                color: Qt.rgba(20/255, 184/255, 166/255, 0.16)
            }

            Row {
                id: bannerRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: 28
                spacing: 24

                Column {
                    width: parent.width - quickActionsCol.width - 24
                    spacing: 8

                    Row {
                        spacing: 8

                        StatusBadge {
                            text: appController.currentPhaseLabel
                            variant: "teal"
                            showDot: true
                        }

                        StatusBadge {
                            text: appController.currentDateText + " · " + appController.currentTimeText
                            variant: "navy"
                        }
                    }

                    Text {
                        text: appController.greetingText + ", " + appController.currentUserName
                        color: Theme.white
                        font.family: Theme.fontFamily
                        font.pixelSize: 26
                        font.weight: Font.Bold
                        width: parent.width
                        elide: Text.ElideRight
                    }

                    Text {
                        text: "Role: " + appController.currentUserRole
                              + "  •  " + dashboardService.roleDashboardTitle
                              + (dashboardService.lastUpdatedText.length > 0
                                 ? "  •  Updated " + dashboardService.lastUpdatedText
                                 : "")
                        color: Theme.textOnDarkMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textBase
                        width: parent.width
                        wrapMode: Text.WordWrap
                        lineHeight: 1.35
                    }
                }

                // Quick Navigation Shortcuts
                Column {
                    id: quickActionsCol
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    Row {
                        spacing: 8

                        Repeater {
                            model: [
                                { id: "patients", label: "Patients", icon: "patients" },
                                { id: "appointments", label: "Appointments", icon: "appointments" }
                            ]
                            delegate: Rectangle {
                                visible: accessControl.canAccessPage(modelData.id)
                                height: 38
                                width: qBtnRow.implicitWidth + 24
                                radius: Theme.radiusSm
                                color: qMouse.containsMouse ? Theme.tealBright : Theme.teal
                                Behavior on color { ColorAnimation { duration: Theme.animFast } }

                                Row {
                                    id: qBtnRow
                                    anchors.centerIn: parent
                                    spacing: 6

                                    AppIcon {
                                        width: 15
                                        height: 15
                                        name: modelData.icon
                                        color: Theme.white
                                        anchors.verticalCenter: parent.verticalCenter
                                    }

                                    Text {
                                        text: modelData.label
                                        color: Theme.white
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.textSm
                                        font.weight: Font.DemiBold
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }

                                MouseArea {
                                    id: qMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: navManager.navigateTo(modelData.id)
                                }
                            }
                        }
                    }

                    Row {
                        spacing: 8

                        Repeater {
                            model: [
                                { id: "beds", label: "Beds & Wards", icon: "beds" },
                                { id: "billing", label: "Billing", icon: "billing" }
                            ]
                            delegate: Rectangle {
                                visible: accessControl.canAccessPage(modelData.id)
                                height: 36
                                width: qBtnRow2.implicitWidth + 24
                                radius: Theme.radiusSm
                                color: qMouse2.containsMouse ? Qt.rgba(1, 1, 1, 0.16) : Qt.rgba(1, 1, 1, 0.08)
                                border.width: 1
                                border.color: Qt.rgba(153/255, 246/255, 228/255, 0.35)

                                Row {
                                    id: qBtnRow2
                                    anchors.centerIn: parent
                                    spacing: 6

                                    AppIcon {
                                        width: 15
                                        height: 15
                                        name: modelData.icon
                                        color: Theme.mint
                                        anchors.verticalCenter: parent.verticalCenter
                                    }

                                    Text {
                                        text: modelData.label
                                        color: Theme.mintSoft
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.textSm
                                        font.weight: Font.Medium
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }

                                MouseArea {
                                    id: qMouse2
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: navManager.navigateTo(modelData.id)
                                }
                            }
                        }
                    }
                }
            }
        }

        // 2) Live Dashboard Controls & Diagnostics Banner
        Row {
            width: parent.width
            spacing: 12

            Column {
                width: parent.width - refreshBtn.width - 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Text {
                    text: dashboardService.roleDashboardTitle
                    color: Theme.navyDeep
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textLg
                    font.weight: Font.Bold
                }

                Text {
                    text: dashboardService.statusSummary
                    color: dashboardService.errorCount > 0
                        ? Theme.warningText
                        : Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
            }

            Rectangle {
                id: refreshBtn
                height: 36
                width: refreshRow.implicitWidth + 24
                radius: Theme.radiusSm
                color: dashboardService.isLoading
                    ? Theme.borderStrong
                    : (refreshMouse.containsMouse ? Theme.tealDark : Theme.teal)
                anchors.verticalCenter: parent.verticalCenter
                Behavior on color { ColorAnimation { duration: Theme.animFast } }

                Row {
                    id: refreshRow
                    anchors.centerIn: parent
                    spacing: 6

                    AppIcon {
                        width: 14
                        height: 14
                        name: "database"
                        color: Theme.white
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        text: dashboardService.isLoading
                            ? "Refreshing..."
                            : (dashboardService.errorCount > 0 ? "Retry Sync" : "Refresh Data")
                        color: Theme.white
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        font.weight: Font.DemiBold
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                MouseArea {
                    id: refreshMouse
                    anchors.fill: parent
                    enabled: !dashboardService.isLoading && appController.isRealAuth
                    hoverEnabled: true
                    cursorShape: (dashboardService.isLoading || !appController.isRealAuth)
                        ? Qt.ArrowCursor : Qt.PointingHandCursor
                    onClicked: dashboardService.refresh()
                }
            }
        }

        // Honest RLS / Schema / Network error summary (shown only when errors occur)
        Rectangle {
            visible: dashboardService.diagnostics.length > 0 || dashboardService.globalError.length > 0
            width: parent.width
            height: diagCol.implicitHeight + 24
            radius: Theme.radiusMd
            color: Theme.warningBg
            border.width: 1
            border.color: "#FDE68A"

            Column {
                id: diagCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 12
                spacing: 4

                Text {
                    text: "Dashboard Data Diagnostics (RLS / Schema / Network)"
                    color: Theme.warningText
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: Font.Bold
                }

                Repeater {
                    model: dashboardService.diagnostics
                    delegate: Text {
                        text: "• " + modelData
                        color: Theme.warningText
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textXs
                        width: parent.width
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // 3) Role-Aware Live KPI Summary Grid
        Grid {
            id: kpiGrid
            width: parent.width
            columns: {
                var n = dashboardService.kpiCards.length
                if (width < 760) return 1
                if (width < 1120) return Math.min(2, Math.max(1, n))
                if (n <= 3 && n > 0) return n
                return 4
            }
            columnSpacing: 16
            rowSpacing: 16

            readonly property real cardWidth: (width - (columns - 1) * columnSpacing) / columns

            Repeater {
                model: dashboardService.kpiCards

                delegate: StatCard {
                    width: kpiGrid.cardWidth
                    label: modelData.label
                    valueText: modelData.valueText
                    caption: modelData.caption
                    iconName: modelData.iconName
                    accentColor: modelData.accentColor
                    badgeText: modelData.badgeText
                    badgeVariant: modelData.badgeVariant
                    clickable: modelData.clickable && accessControl.canAccessPage(modelData.targetPage)
                    onClicked: navManager.navigateTo(modelData.targetPage)
                }
            }
        }
    }
}
