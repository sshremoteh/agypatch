import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 920
    height: 620
    minimumWidth: 680
    minimumHeight: 460
    visible: true
    title: qsTr("Antigravity Patcher")
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    readonly property color surfaceColor: theme.colors.lighter_background || (theme.light ? "#f0f0f0" : "#141416")
    readonly property color borderColor: theme.colors.selection || (theme.light ? "#d4d4d8" : "#27272a")
    readonly property color mutedColor: theme.colors.muted || theme.colors.dark_foreground || (theme.light ? "#52525b" : "#a1a1aa")
    readonly property color okColor: theme.colors.green || "#22c55e"
    readonly property color warnColor: theme.colors.yellow || theme.accent
    readonly property color errColor: theme.colors.red || "#ef4444"

    readonly property var selectedTarget: (backend.selectedIndex >= 0 && backend.selectedIndex < backend.targets.length)
                                          ? backend.targets[backend.selectedIndex]
                                          : null

    function statusColor(status) {
        if (status === "patched") return okColor
        if (status === "unpatched") return warnColor
        if (status === "unknown" || status === "error") return errColor
        return mutedColor
    }

    function statusLabel(status) {
        if (status === "patched") return qsTr("Patched")
        if (status === "unpatched") return qsTr("Unpatched")
        if (status === "unknown") return qsTr("Unknown signature")
        if (status === "checking") return qsTr("Checking...")
        if (status === "error") return qsTr("Error")
        return qsTr("Not found")
    }

    readonly property bool modalOpen: helpDialog.opened

    Shortcut { sequence: "R"; enabled: !win.modalOpen && !backend.busy; onActivated: backend.refresh() }
    Shortcut { sequence: "A"; enabled: !win.modalOpen && !backend.busy; onActivated: backend.patchAll() }
    Shortcut { sequence: "Space"; enabled: !win.modalOpen && !backend.busy; onActivated: backend.patchSelected() }
    Shortcut { sequence: "Shift+Space"; enabled: !win.modalOpen && !backend.busy; onActivated: backend.restoreSelected() }
    Shortcut { sequence: "Up"; enabled: !win.modalOpen; onActivated: backend.selectedIndex = Math.max(0, backend.selectedIndex - 1) }
    Shortcut { sequence: "Down"; enabled: !win.modalOpen; onActivated: backend.selectedIndex = Math.min(backend.targets.length - 1, backend.selectedIndex + 1) }
    Shortcut { sequence: "?"; enabled: !win.modalOpen; onActivated: helpDialog.open() }
    Shortcut { sequence: "Escape"; enabled: win.modalOpen; onActivated: helpDialog.close() }
    Shortcut { sequence: "Q"; enabled: !win.modalOpen; onActivated: Qt.quit() }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Top header bar
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 54
                color: win.surfaceColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    spacing: 12

                    Label {
                        text: qsTr("Antigravity Patcher")
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                        color: theme.foreground
                    }

                    Rectangle {
                        Layout.preferredHeight: 22
                        Layout.preferredWidth: summaryLabel.implicitWidth + 16
                        radius: Math.min(4, theme.radius)
                        color: "transparent"
                        border.width: 1
                        border.color: win.borderColor

                        Label {
                            id: summaryLabel
                            anchors.centerIn: parent
                            text: {
                                const _ = translator.language
                                return qsTr("%1 patched / %2 found").arg(backend.patchedCount).arg(backend.foundCount)
                            }
                            font.pixelSize: 11
                            font.family: "monospace"
                            color: win.mutedColor
                        }
                    }

                    Item { Layout.fillWidth: true }

                    BusyIndicator {
                        running: backend.busy
                        visible: backend.busy
                        Layout.preferredWidth: 22
                        Layout.preferredHeight: 22
                    }

                    Button {
                        objectName: "refreshButton"
                        text: qsTr("Refresh")
                        enabled: !backend.busy
                        flat: true
                        Material.roundedScale: theme.radius
                        onClicked: backend.refresh()
                    }

                    Button {
                        id: patchAllButton
                        objectName: "patchAllButton"
                        text: qsTr("Patch All")
                        enabled: !backend.busy && backend.unpatchedCount > 0
                        highlighted: true
                        Material.roundedScale: theme.radius
                        onClicked: backend.patchAll()
                        contentItem: Label {
                            text: patchAllButton.text
                            color: patchAllButton.enabled ? theme.accentForeground : win.mutedColor
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.weight: Font.Medium
                        }
                    }

                    Button {
                        objectName: "helpButton"
                        text: "?"
                        flat: true
                        Layout.preferredWidth: 36
                        Material.roundedScale: theme.radius
                        onClicked: helpDialog.open()
                    }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: win.borderColor
                }
            }

            // Main two-pane workspace
            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Left pane: targets list
                Rectangle {
                    Layout.preferredWidth: 280
                    Layout.fillHeight: true
                    color: win.surfaceColor

                    ListView {
                        id: targetList
                        objectName: "targetList"
                        anchors.fill: parent
                        anchors.margins: 10
                        clip: true
                        spacing: 4
                        model: backend.targets
                        currentIndex: backend.selectedIndex

                        delegate: Rectangle {
                            id: row
                            required property int index
                            required property var modelData
                            width: ListView.view.width
                            height: 58
                            radius: Math.min(4, theme.radius)
                            color: (index === backend.selectedIndex)
                                   ? win.borderColor
                                   : (rowArea.containsMouse ? Qt.rgba(theme.foreground.r, theme.foreground.g, theme.foreground.b, 0.05) : "transparent")
                            border.width: (index === backend.selectedIndex) ? 1 : 0
                            border.color: theme.accent

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 10

                                Rectangle {
                                    Layout.preferredWidth: 8
                                    Layout.preferredHeight: 8
                                    radius: 4
                                    color: win.statusColor(row.modelData.status)
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 2

                                    Label {
                                        Layout.fillWidth: true
                                        text: row.modelData.name
                                        font.pixelSize: 13
                                        font.weight: Font.Medium
                                        color: theme.foreground
                                        elide: Text.ElideRight
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        text: win.statusLabel(row.modelData.status)
                                        font.pixelSize: 11
                                        color: win.statusColor(row.modelData.status)
                                        elide: Text.ElideRight
                                    }
                                }
                            }

                            MouseArea {
                                id: rowArea
                                anchors.fill: parent
                                hoverEnabled: true
                                onClicked: backend.selectedIndex = row.index
                            }
                        }
                    }

                    Rectangle {
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        anchors.right: parent.right
                        width: 1
                        color: win.borderColor
                    }
                }

                // Right pane: details + activity log
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 22
                        spacing: 16

                        // Selected target detail card
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 8
                            visible: win.selectedTarget !== null

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Label {
                                    objectName: "detailTitle"
                                    text: win.selectedTarget ? win.selectedTarget.name : ""
                                    font.pixelSize: 22
                                    font.weight: Font.DemiBold
                                    color: theme.foreground
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }

                                Rectangle {
                                    Layout.preferredHeight: 24
                                    Layout.preferredWidth: badgeLabel.implicitWidth + 18
                                    radius: Math.min(4, theme.radius)
                                    color: "transparent"
                                    border.width: 1
                                    border.color: win.selectedTarget ? win.statusColor(win.selectedTarget.status) : win.borderColor

                                    Label {
                                        id: badgeLabel
                                        anchors.centerIn: parent
                                        text: win.selectedTarget ? win.statusLabel(win.selectedTarget.status) : ""
                                        font.pixelSize: 11
                                        font.weight: Font.Medium
                                        color: win.selectedTarget ? win.statusColor(win.selectedTarget.status) : win.mutedColor
                                    }
                                }
                            }

                            Label {
                                objectName: "detailPath"
                                Layout.fillWidth: true
                                text: (win.selectedTarget && win.selectedTarget.path)
                                      ? win.selectedTarget.path
                                      : qsTr("Binary not detected on this system")
                                font.family: "monospace"
                                font.pixelSize: 12
                                color: win.mutedColor
                                wrapMode: Text.WrapAnywhere
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10
                                Layout.topMargin: 6

                                Button {
                                    id: patchButton
                                    objectName: "patchButton"
                                    text: (win.selectedTarget && win.selectedTarget.needsRoot)
                                          ? qsTr("Patch (Admin)")
                                          : qsTr("Patch")
                                    enabled: !backend.busy
                                             && win.selectedTarget !== null
                                             && win.selectedTarget.status === "unpatched"
                                    highlighted: true
                                    Material.roundedScale: theme.radius
                                    onClicked: backend.patchSelected()
                                    contentItem: Label {
                                        text: patchButton.text
                                        color: patchButton.enabled ? theme.accentForeground : win.mutedColor
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                        font.weight: Font.Medium
                                    }
                                }

                                Button {
                                    objectName: "restoreButton"
                                    text: qsTr("Restore Backup")
                                    enabled: !backend.busy
                                             && win.selectedTarget !== null
                                             && win.selectedTarget.path !== ""
                                             && win.selectedTarget.status === "patched"
                                    flat: false
                                    Material.roundedScale: theme.radius
                                    onClicked: backend.restoreSelected()
                                }

                                Item { Layout.fillWidth: true }
                            }
                        }

                        // Thin divider
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: win.borderColor
                        }

                        // Log header
                        RowLayout {
                            Layout.fillWidth: true

                            Label {
                                text: qsTr("Activity Log")
                                font.pixelSize: 12
                                font.weight: Font.Medium
                                color: win.mutedColor
                            }

                            Item { Layout.fillWidth: true }

                            Button {
                                text: qsTr("Clear")
                                flat: true
                                enabled: backend.logText.length > 0
                                Material.roundedScale: theme.radius
                                onClicked: backend.clearLog()
                            }
                        }

                        // Monospace log panel
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            color: win.surfaceColor
                            border.width: 1
                            border.color: win.borderColor
                            radius: Math.min(4, theme.radius)

                            ScrollView {
                                anchors.fill: parent
                                anchors.margins: 10
                                clip: true

                                TextArea {
                                    objectName: "logView"
                                    readOnly: true
                                    text: backend.logText
                                    font.family: "monospace"
                                    font.pixelSize: 11
                                    color: theme.foreground
                                    wrapMode: TextEdit.WrapAnywhere
                                    topPadding: 2
                                    leftPadding: 2
                                    rightPadding: 2
                                    bottomPadding: 2
                                    background: Item {}
                                }
                            }

                            Label {
                                anchors.top: parent.top
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.margins: 12
                                visible: backend.logText.length === 0
                                text: qsTr("Ready. Actions and patcher output will appear here.")
                                font.family: "monospace"
                                font.pixelSize: 11
                                color: win.mutedColor
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }
            }

            // Bottom status bar
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 28
                color: win.surfaceColor

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: win.borderColor
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16

                    Label {
                        objectName: "statusBarLabel"
                        text: backend.statusText !== "" ? backend.statusText : qsTr("Ready")
                        font.pixelSize: 11
                        color: win.mutedColor
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Label {
                        text: qsTr("? Shortcuts  ·  Q Quit")
                        font.pixelSize: 11
                        color: win.mutedColor
                    }
                }
            }
        }
    }

    Dialog {
        id: helpDialog
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        title: qsTr("Keyboard Shortcuts")
        standardButtons: Dialog.Close
        Material.roundedScale: theme.radius
        background: Rectangle {
            color: theme.background
            border.color: win.borderColor
            border.width: 1
            radius: theme.radius
        }

        GridLayout {
            columns: 2
            columnSpacing: 24
            rowSpacing: 8
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Label { text: "Up / Down"; font.family: "monospace"; color: theme.accent }
            Label { text: qsTr("Select target"); color: theme.foreground }

            Label { text: "Space"; font.family: "monospace"; color: theme.accent }
            Label { text: qsTr("Patch selected target"); color: theme.foreground }

            Label { text: "Shift + Space"; font.family: "monospace"; color: theme.accent }
            Label { text: qsTr("Restore selected backup"); color: theme.foreground }

            Label { text: "A"; font.family: "monospace"; color: theme.accent }
            Label { text: qsTr("Patch all unpatched targets"); color: theme.foreground }

            Label { text: "R"; font.family: "monospace"; color: theme.accent }
            Label { text: qsTr("Refresh target statuses"); color: theme.foreground }

            Label { text: "?"; font.family: "monospace"; color: theme.accent }
            Label { text: qsTr("Show shortcuts"); color: theme.foreground }

            Label { text: "Q"; font.family: "monospace"; color: theme.accent }
            Label { text: qsTr("Quit"); color: theme.foreground }
        }
    }
}
