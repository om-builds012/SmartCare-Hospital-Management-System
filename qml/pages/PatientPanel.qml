import QtQuick
import QtQuick.Controls
import SmartCare

/** Patient profile, history and the register/edit form. */
Popup {
    id: panel
    property bool editing: false
    property string patientId: ""
    readonly property var rec: patientRecord.record
    readonly property var fields: [
        ["full_name", "Full name (required)"], ["phone", "Phone (required)"],
        ["date_of_birth", "Date of birth (YYYY-MM-DD)"], ["email", "Email"],
        ["gender", "Gender", ["", "Female", "Male", "Other"]],
        ["blood_group", "Blood group", ["", "A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"]],
        ["address", "Address"], ["emergency_contact_name", "Emergency contact name"],
        ["emergency_contact_phone", "Emergency contact phone"]]
    property var form: ({})
    property bool justSaved: false

    function register() { patientRecord.reset(); patientId = ""; form = {}; editing = true; open() }
    function show(id) { justSaved = false; patientId = id; editing = false; patientRecord.open(id); open() }
    function edit() { form = Object.assign({}, rec); editing = true }
    function set(key, value) { form[key] = value }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 640
    height: Math.min(parent.height - 60, 640)
    modal: true
    padding: 24
    closePolicy: editing ? Popup.NoAutoClose : Popup.CloseOnEscape
    onClosed: patientRecord.reset()
    background: Rectangle { radius: Theme.radiusLg; color: Theme.bgCard; border.color: Theme.border }

    Connections {
        target: patientRecord
        function onSaved(id) { patientService.refresh(); panel.show(id); panel.justSaved = true }
    }
    Connections {
        target: appController
        function onSessionChanged() { panel.close() }
    }

    component Label: Text {
        width: parent ? parent.width : 0
        wrapMode: Text.WordWrap
        textFormat: Text.PlainText
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textBase
    }

    contentItem: Item {
        Label {
            id: title
            text: panel.editing ? (panel.patientId ? "Edit patient" : "Register patient")
                                : (panel.rec.full_name || "Patient profile")
            color: Theme.navy
            font.pixelSize: Theme.textXl
            font.weight: Font.Bold
        }

        ScrollView {
            id: scroll
            anchors { top: title.bottom; bottom: messages.top; left: parent.left; right: parent.right; topMargin: 14; bottomMargin: 10 }
            clip: true
            contentWidth: availableWidth

            Column {
                width: scroll.availableWidth
                spacing: 10

                // Form
                Repeater {
                    model: panel.editing ? panel.fields : []
                    delegate: Column {
                        id: field
                        required property var modelData
                        width: parent.width
                        spacing: 4
                        Label { text: field.modelData[1]; color: Theme.textMuted; font.pixelSize: Theme.textSm }
                        TextField {
                            width: parent.width
                            visible: field.modelData.length < 3
                            maximumLength: field.modelData[0] === "address" ? 300 : 100
                            text: panel.form[field.modelData[0]] || ""
                            onTextEdited: panel.set(field.modelData[0], text)
                        }
                        ComboBox {
                            width: parent.width
                            visible: field.modelData.length > 2
                            model: (field.modelData[2] || []).map(v => v || "Not recorded")
                            Component.onCompleted: currentIndex = Math.max(0, (field.modelData[2] || []).indexOf(panel.form[field.modelData[0]] || ""))
                            onActivated: i => panel.set(field.modelData[0], field.modelData[2][i])
                        }
                    }
                }

                // Profile
                Label { visible: !panel.editing && !!panel.rec.patient_code; text: "Patient ID: " + panel.rec.patient_code; color: Theme.tealDark }
                Repeater {
                    model: !panel.editing && panel.rec.id ? panel.fields.slice(1) : []
                    delegate: Label {
                        required property var modelData
                        text: modelData[1].replace(/ \(.*\)/, "") + ": " + (panel.rec[modelData[0]] || "Not recorded")
                    }
                }
                Label { visible: !panel.editing && !!panel.rec.id; text: "Registered: " + String(panel.rec.created_at || "").slice(0, 10) }
                Label { visible: !panel.editing && !!panel.rec.id; text: "History"; color: Theme.navy; font.pixelSize: Theme.textLg; font.weight: Font.DemiBold }
                Label { visible: !panel.editing && !!panel.rec.id && patientRecord.history.length === 0; text: "No history available to your role." }
                Repeater {
                    model: panel.editing ? [] : patientRecord.history
                    delegate: Label {
                        required property var modelData
                        text: [modelData.type, modelData.date, modelData.text].filter(Boolean).join("  |  ")
                    }
                }
            }
        }

        Column {
            id: messages
            anchors { bottom: buttons.top; bottomMargin: 10 }
            width: parent.width
            spacing: 4
            Label { visible: panel.justSaved && !panel.editing; text: "Saved."; color: Theme.tealDark }
            Label { visible: text !== ""; text: patientRecord.error; color: Theme.dangerText }
            Label { visible: text !== ""; text: patientRecord.warning; color: Theme.warningText }
        }

        Row {
            id: buttons
            anchors { bottom: parent.bottom; right: parent.right }
            spacing: 10
            BusyIndicator { height: 36; visible: patientRecord.busy; running: visible }
            AppButton {
                text: panel.editing && panel.patientId ? "Cancel editing" : "Close"
                onClicked: panel.editing && panel.patientId ? panel.show(panel.patientId) : panel.close()
            }
            AppButton { visible: !panel.editing && patientRecord.canEdit && !!panel.rec.id; text: "Edit details"; onClicked: panel.edit() }
            AppButton {
                visible: panel.editing && patientRecord.warning !== ""
                enabled: !patientRecord.busy
                text: "Save anyway"
                onClicked: patientRecord.save(panel.patientId, panel.form, true)
            }
            AppButton {
                visible: panel.editing
                enabled: !patientRecord.busy
                text: panel.patientId ? "Save changes" : "Register patient"
                onClicked: patientRecord.save(panel.patientId, panel.form, false)
            }
        }
    }
}
