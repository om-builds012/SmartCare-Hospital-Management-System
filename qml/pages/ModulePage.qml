import QtQuick
import QtQuick.Controls
import SmartCare

/** Shared screen for Phase 2 modules: tabs, table, details and forms. Logic lives in ModuleService. */
Item {
    id: root
    property string pageId: ""
    property string title: ""
    property var tabList: []
    property var selected: null
    property string pendingAction: ""
    readonly property var columns: moduleService.columns
    readonly property int shown: Math.min(5, columns.length)

    function reload() {
        if (!visible) return
        detail.close(); form.close(); searchField.text = ""; statusBox.currentIndex = 0
        tabList = moduleService.tabs(pageId)
        moduleService.search("")
        moduleService.filterStatus("")
        moduleService.open(tabList.length ? tabList[0].id : "")
    }
    onPageIdChanged: Qt.callLater(reload)
    onVisibleChanged: Qt.callLater(reload)

    Connections {
        target: moduleService
        function onSaved() { form.close(); toast.show("Saved") }
        function onChanged() {
            if (!detail.opened || !root.selected || moduleService.state !== "ready") return
            const fresh = moduleService.rows.find(r => r.id === root.selected.id)
            if (fresh) root.selected = fresh
        }
    }
    Connections {
        target: appController
        function onSessionChanged() { detail.close(); form.close() }
    }

    component Label: Text {
        color: Theme.textSecondary
        textFormat: Text.PlainText
        elide: Text.ElideRight
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textBase
    }
    component Card: Rectangle { radius: Theme.radiusLg; color: Theme.bgCard; border.color: Theme.border }

    Column {
        id: head
        anchors { top: parent.top; left: parent.left; right: parent.right; margins: 24 }
        spacing: 12
        Label { text: root.title; color: Theme.navy; font.pixelSize: Theme.text2Xl; font.weight: Font.Bold }
        Row {
            spacing: 8
            Repeater {
                model: root.tabList
                AppButton {
                    required property var modelData
                    text: modelData.title
                    checked: moduleService.view === modelData.id
                    highlighted: checked
                    onClicked: { searchField.text = ""; statusBox.currentIndex = 0; moduleService.open(modelData.id) }
                }
            }
        }
        Row {
            spacing: 10
            visible: root.tabList.length > 0
            TextField {
                id: searchField
                width: 300
                placeholderText: "Search this list"
                onTextEdited: moduleService.search(text)
            }
            ComboBox {
                id: statusBox
                visible: moduleService.statuses.length > 0
                width: 180
                model: ["All statuses"].concat(moduleService.statuses)
                onActivated: i => moduleService.filterStatus(i === 0 ? "" : model[i])
            }
            AppButton { text: "Refresh"; onClicked: moduleService.open(moduleService.view) }
            AppButton { text: "Add new"; visible: moduleService.canCreate; onClicked: moduleService.newRecord() }
        }
    }

    Card {
        anchors { top: head.bottom; bottom: foot.top; left: head.left; right: head.right; topMargin: 14; bottomMargin: 10 }
        clip: true
        Row {
            id: headings
            x: 18
            width: parent.width - 36
            height: 40
            Repeater {
                model: root.columns.slice(0, root.shown)
                Label {
                    required property var modelData
                    width: headings.width / root.shown
                    height: headings.height
                    verticalAlignment: Text.AlignVCenter
                    text: modelData
                    color: Theme.textMuted
                    font.weight: Font.DemiBold
                }
            }
        }
        ListView {
            anchors { top: headings.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
            clip: true
            visible: moduleService.state === "ready"
            model: moduleService.rows
            ScrollBar.vertical: ScrollBar {}
            delegate: Rectangle {
                id: line
                required property var modelData
                required property int index
                width: ListView.view.width
                height: 44
                color: mouse.containsMouse ? Theme.mintSoft : index % 2 ? Theme.bgPage : Theme.white
                Row {
                    x: 18
                    width: parent.width - 36
                    height: parent.height
                    Repeater {
                        model: line.modelData.cells.slice(0, root.shown)
                        Label {
                            required property var modelData
                            width: (line.width - 36) / root.shown
                            height: line.height
                            verticalAlignment: Text.AlignVCenter
                            text: modelData
                        }
                    }
                }
                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { root.selected = line.modelData; root.pendingAction = ""; detail.open() }
                }
            }
        }
        Label {
            anchors.centerIn: parent
            width: parent.width - 60
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            visible: moduleService.state !== "ready"
            text: root.tabList.length === 0 ? "Your role has no access to this module's records."
                  : moduleService.state === "loading" ? "Loading"
                  : moduleService.state === "error" ? "Could not load. " + moduleService.message
                  : "No records yet."
        }
    }

    Row {
        id: foot
        anchors { bottom: parent.bottom; left: head.left; margins: 16 }
        spacing: 10
        visible: moduleService.state === "ready"
        AppButton { text: "Previous"; enabled: moduleService.page > 0; onClicked: moduleService.movePage(-1) }
        Label { height: 36; verticalAlignment: Text.AlignVCenter; text: "Page " + (moduleService.page + 1) + " of " + moduleService.pageCount }
        AppButton { text: "Next"; enabled: moduleService.page + 1 < moduleService.pageCount; onClicked: moduleService.movePage(1) }
        Label { height: 36; verticalAlignment: Text.AlignVCenter; text: moduleService.message; color: Theme.textMuted }
    }

    Popup {
        id: detail
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 620
        height: Math.min(parent.height - 60, 560)
        modal: true
        padding: 22
        background: Card {}
        contentItem: Item {
            ScrollView {
                id: info
                anchors { top: parent.top; left: parent.left; right: parent.right; bottom: actions.top; bottomMargin: 10 }
                clip: true
                contentWidth: availableWidth
                Column {
                    width: info.availableWidth
                    spacing: 8
                    Repeater {
                        model: root.selected ? root.columns : []
                        Label {
                            required property var modelData
                            required property int index
                            width: parent.width
                            wrapMode: Text.WordWrap
                            text: modelData + ": " + (root.selected.cells[index] || "Not recorded")
                        }
                    }
                }
            }
            Column {
                id: actions
                anchors.bottom: parent.bottom
                width: parent.width
                spacing: 8
                Label { width: parent.width; wrapMode: Text.WordWrap; color: Theme.dangerText; text: moduleService.formError }
                Flow {
                    width: parent.width
                    spacing: 8
                    Repeater {
                        model: root.selected ? root.selected.actions : []
                        AppButton {
                            required property var modelData
                            readonly property bool risky: /Cancel|Discharge|dispensed|completed|no show/.test(modelData)
                            text: root.pendingAction === modelData ? "Click again to confirm" : modelData
                            enabled: !moduleService.busy
                            onClicked: {
                                if (risky && root.pendingAction !== modelData) { root.pendingAction = modelData; return }
                                moduleService.act(root.selected.id, modelData)
                            }
                        }
                    }
                    AppButton { text: "Close"; onClicked: detail.close() }
                }
            }
        }
    }

    Popup {
        id: form
        property var values: ({})
        property int revision: 0
        function openForm() { values = {}; revision++; open() }
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 560
        height: Math.min(parent.height - 40, 620)
        modal: true
        padding: 22
        closePolicy: Popup.NoAutoClose
        background: Card {}
        contentItem: Item {
            Label { id: formTitle; text: moduleService.formTitle; color: Theme.navy; font.pixelSize: Theme.textXl; font.weight: Font.Bold }
            ScrollView {
                id: fields
                anchors { top: formTitle.bottom; left: parent.left; right: parent.right; bottom: formButtons.top; topMargin: 12; bottomMargin: 10 }
                clip: true
                contentWidth: availableWidth
                Column {
                    width: fields.availableWidth
                    spacing: 8
                    Repeater {
                        model: moduleService.formFields
                        Column {
                            id: field
                            required property var modelData
                            width: parent.width
                            spacing: 3
                            readonly property string current: form.values[modelData.key] !== undefined ? form.values[modelData.key] : modelData.value
                            Label { text: field.modelData.label; color: Theme.textMuted }
                            TextField {
                                width: parent.width
                                visible: !field.modelData.choice
                                text: field.current
                                onTextEdited: form.values[field.modelData.key] = text
                            }
                            ComboBox {
                                id: combo
                                // Doctors are narrowed to the chosen department
                                readonly property var options: {
                                    const dep = form.revision >= 0 ? form.values["department_id"] : ""
                                    return field.modelData.key === "doctor_id" && dep
                                        ? field.modelData.options.filter(o => o.group === dep) : field.modelData.options
                                }
                                function sync() {
                                    const i = model.findIndex(o => o.value === field.current)
                                    if (i < 0 && field.current && options.length) form.values[field.modelData.key] = ""
                                    currentIndex = Math.max(0, i)
                                }
                                onModelChanged: Qt.callLater(sync)
                                width: parent.width
                                visible: field.modelData.choice
                                textRole: "label"
                                model: [{ value: "", label: "Select" }].concat(options)
                                Component.onCompleted: sync()
                                onActivated: i => {
                                    form.values[field.modelData.key] = model[i].value
                                    if (field.modelData.key === "department_id") form.revision++
                                }
                            }
                        }
                    }
                }
            }
            Column {
                id: formButtons
                anchors.bottom: parent.bottom
                width: parent.width
                spacing: 8
                Label { width: parent.width; wrapMode: Text.WordWrap; color: Theme.dangerText; text: moduleService.formError }
                Row {
                    spacing: 10
                    AppButton {
                        text: "Save"
                        enabled: !moduleService.busy
                        onClicked: {
                            const all = {}
                            for (const f of moduleService.formFields)
                                all[f.key] = form.values[f.key] !== undefined ? form.values[f.key] : f.value
                            moduleService.submit(all)
                        }
                    }
                    AppButton { text: "Cancel"; onClicked: form.close() }
                }
            }
        }
    }

    Rectangle {
        id: toast
        function show(message) { toastText.text = message; visible = true; hide.restart() }
        parent: Overlay.overlay
        visible: false
        z: 100
        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter; bottomMargin: 24 }
        width: toastText.implicitWidth + 40
        height: 40
        radius: Theme.radiusMd
        color: Theme.tealDark
        Label { id: toastText; anchors.centerIn: parent; color: Theme.white }
        Timer { id: hide; interval: 2500; onTriggered: toast.visible = false }
    }

    // "Add new" also opens the form
    Connections {
        target: moduleService
        function onFormRequested() { if (root.visible) form.openForm() }
    }
}
