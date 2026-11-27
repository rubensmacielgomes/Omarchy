import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 720
    height: 520
    minimumWidth: 560
    minimumHeight: 440
    visible: true
    title: qsTr("Currency converter")
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false

    Component.onCompleted: backend.refresh()

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    // Space must stay typeable inside the amount field.
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !amountField.activeFocus && !fromCombo.activeFocus && !toCombo.activeFocus
        onActivated: backend.swap()
    }
    Shortcut { sequence: "Ctrl+R"; context: Qt.ApplicationShortcut; onActivated: backend.refresh() }
    Shortcut { sequence: "Return"; context: Qt.ApplicationShortcut; onActivated: backend.copyResult() }
    Shortcut {
        sequence: "Esc"
        context: Qt.ApplicationShortcut
        enabled: win.helpVisible
        onActivated: win.helpVisible = false
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            Label {
                text: qsTr("Currency converter")
                font.pixelSize: 26
                font.bold: true
                Material.foreground: theme.accent
            }

            TextField {
                id: amountField
                Layout.fillWidth: true
                placeholderText: qsTr("Amount")
                text: backend.amount
                selectByMouse: true
                onTextEdited: backend.setAmount(text)
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label { text: qsTr("From"); font.pixelSize: 12; opacity: 0.7 }
                    ComboBox {
                        id: fromCombo
                        Layout.fillWidth: true
                        model: backend.currencyCodes
                        currentIndex: Math.max(0, backend.currencyCodes.indexOf(backend.from))
                        onActivated: (index) => backend.setFrom(backend.currencyCodes[index])
                        delegate: ItemDelegate {
                            width: fromCombo.width
                            text: modelData + (backend.currencyName(modelData) ? " — " + backend.currencyName(modelData) : "")
                        }
                    }
                }

                Button {
                    text: qsTr("Swap")
                    flat: true
                    onClicked: backend.swap()
                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Space: swap currencies")
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label { text: qsTr("To"); font.pixelSize: 12; opacity: 0.7 }
                    ComboBox {
                        id: toCombo
                        Layout.fillWidth: true
                        model: backend.currencyCodes
                        currentIndex: Math.max(0, backend.currencyCodes.indexOf(backend.to))
                        onActivated: (index) => backend.setTo(backend.currencyCodes[index])
                        delegate: ItemDelegate {
                            width: toCombo.width
                            text: modelData + (backend.currencyName(modelData) ? " — " + backend.currencyName(modelData) : "")
                        }
                    }
                }
            }

            Pane {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Material.elevation: 2
                Material.roundedScale: Math.min(4, theme.radius)

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 4

                    Label {
                        text: qsTr("Result")
                        font.pixelSize: 13
                        opacity: 0.7
                    }
                    Label {
                        Layout.fillWidth: true
                        text: backend.result
                        font.pixelSize: 32
                        font.bold: true
                        wrapMode: Text.WrapAnywhere
                    }
                    Item { Layout.fillHeight: true }
                    Label {
                        text: qsTr("Rate")
                        font.pixelSize: 12
                        opacity: 0.7
                    }
                    Label {
                        Layout.fillWidth: true
                        text: backend.rate
                        font.pixelSize: 13
                        wrapMode: Text.WrapAnywhere
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Button {
                    text: qsTr("Refresh rates")
                    enabled: !backend.busy
                    onClicked: backend.refresh()
                }
                Button {
                    text: qsTr("Copy result")
                    onClicked: backend.copyResult()
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: backend.updated ? qsTr("Updated") + ": " + backend.updated : ""
                    font.pixelSize: 12
                    opacity: 0.7
                }
            }

            Label {
                Layout.fillWidth: true
                text: backend.status
                font.pixelSize: 12
                wrapMode: Text.Wrap
                color: backend.statusKind === "error" ? "#ff9e64" : backend.statusKind === "ok" ? theme.accent : "#8a8a95"
            }
        }

        // The ? overlay lists the shortcuts instead of hiding them in docs.
        Rectangle {
            visible: win.helpVisible
            z: 10
            anchors.fill: parent
            color: "#cc0e0e10"

            MouseArea {
                anchors.fill: parent
                onClicked: win.helpVisible = false
            }

            Pane {
                anchors.centerIn: parent
                width: Math.min(420, parent.width - 48)
                Material.elevation: 3
                Material.roundedScale: Math.min(4, theme.radius)

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label {
                        text: qsTr("Shortcuts")
                        font.pixelSize: 20
                        font.bold: true
                        Material.foreground: theme.accent
                    }
                    Label { text: qsTr("Space: swap currencies") }
                    Label { text: qsTr("Ctrl+R: refresh rates") }
                    Label { text: qsTr("Enter: copy result") }
                    Label { text: qsTr("?: show this help") }
                    Label { text: qsTr("Esc: close help") }
                    Label { text: qsTr("Q: quit") }
                    Button {
                        Layout.alignment: Qt.AlignRight
                        text: qsTr("Close")
                        onClicked: win.helpVisible = false
                    }
                }
            }
        }
    }
}
