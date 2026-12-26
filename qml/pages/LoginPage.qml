import QtQuick
import QtQuick.Controls
import SmartCare

/**
 * Welcome & Sign-In screen with an interactive 3D medical emblem (Qt Quick 3D)
 * or graceful animated 2D fallback when Quick 3D is unavailable.
 *
 * Phase 1 Note: Enters UI Preview Mode with client-side validation.
 * Real Supabase Auth login replaces preview mode in Phase 2.
 */
Item {
    id: root
    property bool showPassword: false

    // Two-column split layout
    Row {
        anchors.fill: parent

        // LEFT: Deep Navy Interactive Hero Showcase
        Rectangle {
            width: Math.max(460, parent.width * 0.56)
            height: parent.height
            clip: true

            gradient: Gradient {
                GradientStop { position: 0.0; color: Theme.navyDeep }
                GradientStop { position: 0.55; color: "#0D2B4E" }
                GradientStop { position: 1.0; color: "#0A3A4A" }
            }

            // Subtle ambient mint glow top-right
            Rectangle {
                width: 420
                height: 420
                radius: 210
                x: parent.width - 210
                y: -140
                color: Qt.rgba(20/255, 184/255, 166/255, 0.14)
            }

            // Brand header top-left
            Row {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.margins: 36
                spacing: 12
                z: 2

                AppIcon {
                    width: 42
                    height: 42
                    name: "logo"
                    color: Theme.tealBright
                    anchors.verticalCenter: parent.verticalCenter
                }

                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 0

                    Text {
                        text: "SmartCare"
                        color: Theme.white
                        font.family: Theme.fontFamily
                        font.pixelSize: 24
                        font.weight: Font.Bold
                    }

                    Text {
                        text: "Integrated Hospital Management System"
                        color: Theme.mintBorder
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                    }
                }
            }

            // 3D Medical Illustration (auto-selects Quick 3D or 2D fallback)
            Loader {
                id: heroLoader
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -20
                width: Math.min(parent.width * 0.88, 560)
                height: Math.min(parent.height * 0.58, 440)
                source: appController.hasQuick3D
                    ? "qrc:/SmartCare/qml/components/Hero3DScene.qml"
                    : "qrc:/SmartCare/qml/components/Hero2DFallback.qml"
            }

            // Bottom marketing/value strip
            Column {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 38
                spacing: 14
                z: 2

                StatusBadge {
                    text: appController.hasQuick3D
                        ? "Qt Quick 3D Active"
                        : "Animated 2D Fallback Active"
                    variant: "teal"
                    showDot: true
                }

                Text {
                    text: "One connected workspace for modern multi-specialty care."
                    color: Theme.white
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.text2Xl
                    font.weight: Font.Bold
                    width: parent.width
                    wrapMode: Text.WordWrap
                    lineHeight: 1.2
                }

                Text {
                    text: "Built in C++17 & Qt 6 with centralized Supabase PostgreSQL architecture covering patients, doctors, OPD, IPD, emergency, lab, pharmacy, beds, billing, and analytics."
                    color: Theme.textOnDarkMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textBase
                    width: parent.width
                    wrapMode: Text.WordWrap
                    lineHeight: 1.45
                }

                Row {
                    spacing: 10
                    Repeater {
                        model: ["C++17 Core", "Qt 6 / QML", "Supabase Ready", "RBAC Architecture"]
                        delegate: Rectangle {
                            height: 26
                            width: chipLbl.implicitWidth + 18
                            radius: Theme.radiusPill
                            color: Qt.rgba(1, 1, 1, 0.08)
                            border.width: 1
                            border.color: Qt.rgba(153/255, 246/255, 228/255, 0.25)

                            Text {
                                id: chipLbl
                                anchors.centerIn: parent
                                text: modelData
                                color: Theme.mint
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                font.weight: Font.Medium
                            }
                        }
                    }
                }
            }
        }

        // RIGHT: Clean White Sign-In Panel
        Rectangle {
            width: parent.width - Math.max(460, parent.width * 0.56)
            height: parent.height
            color: Theme.bgPage

            Rectangle {
                anchors.centerIn: parent
                width: Math.min(parent.width - 64, 420)
                height: loginCol.implicitHeight + 56
                radius: Theme.radiusXl
                color: Theme.white
                border.width: 1
                border.color: Theme.border

                Column {
                    id: loginCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 28
                    spacing: 16

                    Column {
                        width: parent.width
                        spacing: 6

                        StatusBadge {
                            text: "Phase 2B · Supabase Auth"
                            variant: "teal"
                            showDot: true
                        }

                        Text {
                            text: "Welcome back"
                            color: Theme.navyDeep
                            font.family: Theme.fontFamily
                            font.pixelSize: 26
                            font.weight: Font.Bold
                        }

                        Text {
                            text: "Sign in with your SmartCare Supabase account. Access is verified against your role in public.profiles."
                            color: Theme.textMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textBase
                            width: parent.width
                            wrapMode: Text.WordWrap
                            lineHeight: 1.35
                        }
                    }

                    // Config warning notice (only when supabase.json missing/invalid)
                    Rectangle {
                        visible: !appConfig.isConfigured
                        width: parent.width
                        height: cfgWarnText.implicitHeight + 14
                        radius: Theme.radiusSm
                        color: Theme.warningBg
                        border.width: 1
                        border.color: "#FDE68A"

                        Text {
                            id: cfgWarnText
                            anchors.centerIn: parent
                            width: parent.width - 20
                            text: appConfig.statusMessage
                            color: Theme.warningText
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            wrapMode: Text.WordWrap
                        }
                    }

                    // Email Field
                    Column {
                        width: parent.width
                        spacing: 6

                        Text {
                            text: "Email Address"
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.DemiBold
                        }

                        Rectangle {
                            width: parent.width
                            height: 44
                            radius: Theme.radiusSm
                            color: Theme.white
                            border.width: 1.2
                            border.color: emailField.activeFocus ? Theme.teal : Theme.borderStrong

                            AppIcon {
                                anchors.left: parent.left
                                anchors.leftMargin: 12
                                anchors.verticalCenter: parent.verticalCenter
                                width: 17
                                height: 17
                                name: "mail"
                                color: emailField.activeFocus ? Theme.teal : Theme.textLight
                            }

                            TextField {
                                id: emailField
                                anchors.fill: parent
                                anchors.leftMargin: 34
                                placeholderText: "name@hospital.org"
                                enabled: !appController.isAuthBusy
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textBase
                                color: Theme.textPrimary
                                background: Item {}
                                selectByMouse: true
                                onTextChanged: appController.clearError()
                                onAccepted: passField.forceActiveFocus()
                            }
                        }
                    }

                    // Password Field
                    Column {
                        width: parent.width
                        spacing: 6

                        Text {
                            text: "Password"
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            font.weight: Font.DemiBold
                        }

                        Rectangle {
                            width: parent.width
                            height: 44
                            radius: Theme.radiusSm
                            color: Theme.white
                            border.width: 1.2
                            border.color: passField.activeFocus ? Theme.teal : Theme.borderStrong

                            AppIcon {
                                anchors.left: parent.left
                                anchors.leftMargin: 12
                                anchors.verticalCenter: parent.verticalCenter
                                width: 17
                                height: 17
                                name: "lock"
                                color: passField.activeFocus ? Theme.teal : Theme.textLight
                            }

                            TextField {
                                id: passField
                                anchors.fill: parent
                                anchors.leftMargin: 34
                                anchors.rightMargin: 56
                                placeholderText: "Enter password (min. 6 chars)"
                                enabled: !appController.isAuthBusy
                                echoMode: root.showPassword ? TextInput.Normal : TextInput.Password
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textBase
                                color: Theme.textPrimary
                                background: Item {}
                                selectByMouse: true
                                onTextChanged: appController.clearError()
                                onAccepted: appController.signInWithSupabase(emailField.text, passField.text)
                            }

                            Text {
                                anchors.right: parent.right
                                anchors.rightMargin: 12
                                anchors.verticalCenter: parent.verticalCenter
                                text: root.showPassword ? "Hide" : "Show"
                                color: Theme.teal
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textXs
                                font.weight: Font.DemiBold

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.showPassword = !root.showPassword
                                }
                            }
                        }
                    }

                    // Validation Error Banner
                    Rectangle {
                        visible: appController.lastError.length > 0
                        width: parent.width
                        height: errText.implicitHeight + 16
                        radius: Theme.radiusSm
                        color: Theme.dangerBg
                        border.width: 1
                        border.color: "#FECACA"

                        Text {
                            id: errText
                            anchors.centerIn: parent
                            width: parent.width - 24
                            text: appController.lastError
                            color: Theme.dangerText
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            wrapMode: Text.WordWrap
                        }
                    }

                    // Loading status feedback
                    Rectangle {
                        visible: appController.isAuthBusy && appController.authStatusMessage.length > 0
                        width: parent.width
                        height: statusTxt.implicitHeight + 14
                        radius: Theme.radiusSm
                        color: Theme.infoBg
                        border.width: 1
                        border.color: "#BFDBFE"

                        Text {
                            id: statusTxt
                            anchors.centerIn: parent
                            width: parent.width - 24
                            text: appController.authStatusMessage
                            color: Theme.infoText
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            wrapMode: Text.WordWrap
                        }
                    }

                    // Primary Real Supabase Sign In Button
                    Rectangle {
                        width: parent.width
                        height: 46
                        radius: Theme.radiusSm
                        color: appController.isAuthBusy
                            ? Theme.borderStrong
                            : (signInMouse.pressed
                                ? "#0B5E58"
                                : (signInMouse.containsMouse ? Theme.tealDark : Theme.teal))
                        Behavior on color { ColorAnimation { duration: Theme.animFast } }

                        Text {
                            anchors.centerIn: parent
                            text: appController.isAuthBusy ? "Signing in..." : "Sign In"
                            color: Theme.white
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textMd
                            font.weight: Font.Bold
                        }

                        MouseArea {
                            id: signInMouse
                            anchors.fill: parent
                            enabled: !appController.isAuthBusy
                            hoverEnabled: true
                            cursorShape: appController.isAuthBusy ? Qt.ArrowCursor : Qt.PointingHandCursor
                            onClicked: appController.signInWithSupabase(
                                emailField.text, passField.text
                            )
                        }
                    }

                    // Visual divider separating real auth from development preview mode
                    Row {
                        width: parent.width
                        spacing: 10

                        Rectangle {
                            width: (parent.width - devDivTxt.implicitWidth - 20) / 2
                            height: 1
                            color: Theme.border
                            anchors.verticalCenter: parent.verticalCenter
                        }

                        Text {
                            id: devDivTxt
                            text: "DEV PREVIEW ONLY"
                            color: Theme.textLight
                            font.family: Theme.fontFamily
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                            font.letterSpacing: 0.6
                            anchors.verticalCenter: parent.verticalCenter
                        }

                        Rectangle {
                            width: (parent.width - devDivTxt.implicitWidth - 20) / 2
                            height: 1
                            color: Theme.border
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    // Separate Development Preview Mode (offline role preview — never issues tokens)
                    Row {
                        width: parent.width
                        spacing: 8

                        ComboBox {
                            id: roleBox
                            width: parent.width * 0.48
                            height: 40
                            enabled: !appController.isAuthBusy
                            model: appController.availableRoles
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm

                            background: Rectangle {
                                radius: Theme.radiusSm
                                color: Theme.white
                                border.width: 1
                                border.color: roleBox.activeFocus ? Theme.teal : Theme.borderStrong
                            }

                            contentItem: Text {
                                leftPadding: 10
                                rightPadding: 22
                                text: roleBox.displayText
                                color: Theme.textPrimary
                                font: roleBox.font
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle {
                            width: parent.width * 0.52 - 8
                            height: 40
                            radius: Theme.radiusSm
                            color: previewMouse.containsMouse ? Theme.warningBg : Theme.white
                            border.width: 1
                            border.color: Theme.warning

                            Text {
                                anchors.centerIn: parent
                                text: "UI Preview Mode"
                                color: Theme.warningText
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textSm
                                font.weight: Font.DemiBold
                            }

                            MouseArea {
                                id: previewMouse
                                anchors.fill: parent
                                enabled: !appController.isAuthBusy
                                hoverEnabled: true
                                cursorShape: appController.isAuthBusy ? Qt.ArrowCursor : Qt.PointingHandCursor
                                onClicked: appController.enterUiPreview(roleBox.currentText)
                            }
                        }
                    }

                    // Security note footer
                    Row {
                        width: parent.width
                        spacing: 8

                        AppIcon {
                            width: 15
                            height: 15
                            name: "shield"
                            color: Theme.teal
                            anchors.top: parent.top
                            anchors.topMargin: 2
                        }

                        Text {
                            width: parent.width - 23
                            text: "Zero service_role secrets stored in desktop code. Fictional demo data only."
                            color: Theme.textLight
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
}
