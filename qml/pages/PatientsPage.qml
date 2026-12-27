import QtQuick
import QtQuick.Controls
import SmartCare

/**
 * Patient directory (Phase 2D, Stage 1). Display only: all querying,
 * searching, sorting and paging happens in PatientService (C++).
 */
Item {
    id: root

    readonly property string viewState: patientService.state
    // Column widths as fractions of the table width
    readonly property var cols: [0.15, 0.32, 0.18, 0.19, 0.16]

    onVisibleChanged: if (visible) patientService.refresh()

    Connections {
        target: patientService
        // Empties the search box after sign-out or a role change
        function onChanged() {
            if (patientService.searchText === "" && !searchDelay.running && !searchField.activeFocus)
                searchField.text = ""
        }
    }

    PatientPanel { id: patientPanel }

    // Wait until typing pauses before querying
    Timer {
        id: searchDelay
        interval: 350
        onTriggered: patientService.search(searchField.text)
    }

    component ActionButton: Button {
        id: btn
        implicitHeight: 36
        leftPadding: 16
        rightPadding: 16
        contentItem: Text {
            text: btn.text
            color: btn.enabled ? Theme.textSecondary : Theme.textLight
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            font.weight: Font.DemiBold
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: Theme.radiusSm
            color: btn.hovered && btn.enabled ? Theme.bgSubtle : Theme.white
            border.width: btn.visualFocus ? 2 : 1
            border.color: btn.visualFocus ? Theme.teal : Theme.borderStrong
        }
    }

    component Cell: Text {
        height: parent.height
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        textFormat: Text.PlainText
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textBase
    }

    component HeaderCell: AbstractButton {
        id: head
        property string sortKey: ""
        readonly property bool active: sortKey !== "" && patientService.sortColumn === sortKey
        height: parent.height
        enabled: sortKey !== ""
        onClicked: patientService.sortBy(sortKey)
        contentItem: Text {
            text: head.text + (head.active ? (patientService.sortAscending ? "  ▲" : "  ▼") : "")
            color: head.active || head.visualFocus ? Theme.tealDark : Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            font.weight: Font.DemiBold
            font.underline: head.visualFocus
            verticalAlignment: Text.AlignVCenter
        }
    }

    Item {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.margins: 24
        width: Math.min(parent.width - 48, Theme.contentMaxWidth)

        Column {
            id: header
            width: parent.width
            spacing: 4

            Text {
                text: "Patients"
                color: Theme.navy
                font.family: Theme.fontFamily
                font.pixelSize: Theme.text2Xl
                font.weight: Font.Bold
            }
            Text {
                text: patientService.role === "Doctor" ? "Patients who have appointments with you"
                                                       : patientService.role === "Admin" || patientService.role === "Receptionist" ? "Registered patients"
                                                       : "Patients linked to your current work"
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
            }
        }

        Item {
            id: toolbar
            anchors.top: header.bottom
            anchors.topMargin: 16
            width: parent.width
            height: 40

            TextField {
                id: searchField
                width: Math.min(420, parent.width - 430)
                height: parent.height
                leftPadding: 14
                enabled: root.viewState !== "noAccess" && root.viewState !== "preview"
                placeholderText: "Search by name, patient ID or phone"
                placeholderTextColor: Theme.textLight
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textBase
                maximumLength: 80
                onTextEdited: searchDelay.restart()
                onAccepted: { searchDelay.stop(); patientService.search(text) }
                background: Rectangle {
                    radius: Theme.radiusSm
                    color: Theme.white
                    border.width: searchField.activeFocus ? 2 : 1
                    border.color: searchField.activeFocus ? Theme.teal : Theme.borderStrong
                }
            }

            ComboBox {
                id: genderFilter
                anchors.left: searchField.right
                anchors.leftMargin: 10
                width: 150
                height: parent.height
                enabled: searchField.enabled
                model: ["All genders", "Female", "Male", "Other"]
                onActivated: i => patientService.filterGender(i === 0 ? "" : model[i])
                Connections {
                    target: appController
                    function onSessionChanged() { genderFilter.currentIndex = 0 }
                }
            }

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10
                ActionButton { text: "Refresh"; enabled: root.viewState !== "loading"; onClicked: patientService.refresh() }
                ActionButton { text: "Register patient"; visible: patientRecord.canEdit; onClicked: patientPanel.register() }
            }
        }

        Rectangle {
            id: card
            anchors.top: toolbar.bottom
            anchors.topMargin: 14
            anchors.bottom: footer.top
            anchors.bottomMargin: 12
            width: parent.width
            radius: Theme.radiusLg
            color: Theme.bgCard
            border.width: 1
            border.color: Theme.border
            clip: true

            Row {
                id: headRow
                x: 20
                width: parent.width - 40
                height: 44
                HeaderCell { width: parent.width * root.cols[0]; text: "Patient ID"; sortKey: "patient_code" }
                HeaderCell { width: parent.width * root.cols[1]; text: "Name"; sortKey: "full_name" }
                HeaderCell { width: parent.width * root.cols[2]; text: "Age and gender" }
                HeaderCell { width: parent.width * root.cols[3]; text: "Phone" }
                HeaderCell { width: parent.width * root.cols[4]; text: "Registered"; sortKey: "created_at" }
            }

            Rectangle { id: divider; anchors.top: headRow.bottom; width: parent.width; height: 1; color: Theme.border }

            ListView {
                anchors.top: divider.bottom
                anchors.bottom: parent.bottom
                width: parent.width
                clip: true
                visible: root.viewState === "ready"
                model: patientService.patients
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    width: ListView.view.width
                    height: 46
                    color: rowMouse.containsMouse ? Theme.mintSoft : index % 2 ? Theme.bgPage : Theme.white
                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: patientPanel.show(modelData.id)
                    }

                    Row {
                        x: 20
                        width: parent.width - 40
                        height: parent.height
                        Cell { width: parent.width * root.cols[0]; text: modelData.code; color: Theme.tealDark }
                        Cell { width: parent.width * root.cols[1]; text: modelData.name; color: Theme.textPrimary; font.weight: Font.DemiBold }
                        Cell { width: parent.width * root.cols[2]; text: [modelData.age, modelData.gender].filter(Boolean).join(", ") || "Not recorded" }
                        Cell { width: parent.width * root.cols[3]; text: modelData.phone }
                        Cell { width: parent.width * root.cols[4]; text: modelData.registered }
                    }
                }
            }

            // Loading, empty, error and no-access states
            Column {
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 460)
                spacing: 10
                visible: root.viewState !== "ready"

                BusyIndicator {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: root.viewState === "loading"
                    running: visible
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    color: root.viewState === "error" ? Theme.dangerText : Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textLg
                    font.weight: Font.DemiBold
                    text: {
                        switch (root.viewState) {
                        case "loading": return "Loading patients"
                        case "error": return "Could not load patients"
                        case "preview": return "Sign in to see patients"
                        case "noAccess": return "No access to patient records"
                        default: return patientService.searchText || genderFilter.currentIndex > 0 ? "No matching patients" : "No patients to show"
                        }
                    }
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textBase
                    text: {
                        switch (root.viewState) {
                        case "loading": return ""
                        case "error": return patientService.errorMessage
                        case "preview": return "Preview mode does not read the database."
                        case "noAccess": return "The database does not yet allow your role to view patients. Ask an administrator."
                        default:
                            if (patientService.searchText) return "Check the spelling, or search by patient ID or phone."
                            return patientService.role === "Doctor" ? "Patients appear here once they have an appointment with you."
                                                                    : "Registered patients will appear here."
                        }
                    }
                }
                ActionButton {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: root.viewState === "error"
                    text: "Try again"
                    onClicked: patientService.refresh()
                }
            }
        }

        Item {
            id: footer
            anchors.bottom: parent.bottom
            width: parent.width
            height: 36

            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: root.viewState === "ready"
                text: patientService.totalCount + (patientService.totalCount === 1 ? " patient" : " patients")
                color: Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }

            Row {
                anchors.right: parent.right
                spacing: 12
                visible: root.viewState === "ready"

                ActionButton { text: "Previous"; enabled: patientService.page > 0; onClicked: patientService.previousPage() }
                Text {
                    height: 36
                    verticalAlignment: Text.AlignVCenter
                    text: "Page " + (patientService.page + 1) + " of " + patientService.pageCount
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }
                ActionButton { text: "Next"; enabled: patientService.page + 1 < patientService.pageCount; onClicked: patientService.nextPage() }
            }
        }
    }
}
