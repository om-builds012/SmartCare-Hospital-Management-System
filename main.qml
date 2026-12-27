import QtQuick
import QtQuick.Controls
import SmartCare

/**
 * SmartCare root application window.
 * Switches smoothly between LoginPage and the authenticated workspace shell
 * (horizontal TopNavBar on EVERY page + smooth content transition + toast banner).
 */
ApplicationWindow {
    id: window
    visible: true
    width: 1360
    height: 820
    minimumWidth: 1024
    minimumHeight: 680
    title: "SmartCare – Integrated Hospital Management System"
    color: Theme.bgPage

    // Toast notification state
    property bool toastVisible: false
    property string toastTitle: ""
    property string toastMessage: ""
    property string toastSeverity: "info"

    Timer {
        id: toastTimer
        interval: 4200
        onTriggered: window.toastVisible = false
    }

    Connections {
        target: appController
        function onToastRequested(title, message, severity) {
            window.toastTitle = title
            window.toastMessage = message
            window.toastSeverity = severity
            window.toastVisible = true
            toastTimer.restart()
        }
    }

    // 1) Welcome / Login Screen
    LoginPage {
        id: loginView
        anchors.fill: parent
        visible: !appController.isAuthenticated
        opacity: appController.isAuthenticated ? 0.0 : 1.0
        Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }
    }

    // 2) Authenticated Workspace Shell (Top Horizontal Navigation + Page Body)
    Item {
        id: workspaceShell
        anchors.fill: parent
        visible: appController.isAuthenticated
        opacity: appController.isAuthenticated ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }

        TopNavBar {
            id: topNav
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            z: 20
            onSignOutRequested: signOutDialog.open()
        }

        // Main Page Container
        Item {
            id: pageContainer
            anchors.top: topNav.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right

            // Smooth cross-fade when switching pages
            DashboardPage {
                anchors.fill: parent
                visible: navManager.currentPageId === "dashboard"
                opacity: visible ? 1.0 : 0.0
                Behavior on opacity { NumberAnimation { duration: Theme.animFast } }
            }

            PatientsPage {
                anchors.fill: parent
                visible: navManager.currentPageId === "patients"
                opacity: visible ? 1.0 : 0.0
                Behavior on opacity { NumberAnimation { duration: Theme.animFast } }
            }

            ModulePage {
                anchors.fill: parent
                visible: navManager.currentPageId !== "dashboard" && navManager.currentPageId !== "patients"
                opacity: visible ? 1.0 : 0.0
                pageId: navManager.currentPageId
                title: navManager.currentPageInfo.title || ""
                Behavior on opacity { NumberAnimation { duration: Theme.animFast } }
            }
        }
    }

    // 3) Sign Out Confirmation Modal
    ConfirmDialog {
        id: signOutDialog
        titleText: "Sign out of SmartCare?"
        bodyText: appController.isRealAuth
            ? "Your Supabase Auth session will be revoked and local in-memory tokens will be cleared."
            : "You will return to the welcome/login screen. Preview mode does not create a real Supabase session."
        confirmLabel: "Sign Out"
        destructive: true
        onConfirmed: {
            navManager.resetToDashboard()
            appController.signOut()
        }
    }

    // 4) Non-intrusive Toast Notification Overlay
    Rectangle {
        id: toastCard
        z: 100
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 22
        width: 360
        height: toastContent.implicitHeight + 24
        radius: Theme.radiusMd
        color: Theme.navyDeep
        border.width: 1
        border.color: {
            switch (window.toastSeverity) {
            case "success": return Theme.success
            case "warning": return Theme.warning
            case "danger": return Theme.danger
            default: return Theme.tealBright
            }
        }
        visible: opacity > 0.01
        opacity: window.toastVisible ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: Theme.animNormal } }

        Row {
            id: toastContent
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.margins: 14
            spacing: 12

            Rectangle {
                width: 4
                height: Math.max(30, toastTextCol.implicitHeight)
                radius: 2
                color: toastCard.border.color
                anchors.verticalCenter: parent.verticalCenter
            }

            Column {
                id: toastTextCol
                width: parent.width - 42
                spacing: 2

                Text {
                    text: window.toastTitle
                    color: Theme.white
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    font.weight: Font.Bold
                }

                Text {
                    text: window.toastMessage
                    color: Theme.textOnDarkMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textXs
                    width: parent.width
                    wrapMode: Text.WordWrap
                }
            }

            Text {
                text: "×"
                color: Theme.textOnDarkMuted
                font.pixelSize: 18
                anchors.top: parent.top

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: window.toastVisible = false
                }
            }
        }
    }
}
