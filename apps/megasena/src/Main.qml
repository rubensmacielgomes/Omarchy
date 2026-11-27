import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 960
    height: 760
    minimumWidth: 720
    minimumHeight: 560
    visible: true
    title: qsTr("Mega-Sena result and check")
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool dirty: false
    property bool carregando: true
    property bool forcarSaida: false

    Component.onCompleted: win.carregando = false

    Connections {
        target: backend
        function onJogosAlteradosChanged() { win.dirty = backend.jogosAlterados; }
    }

    onClosing: function close(event) {
        if (win.dirty && !win.forcarSaida) {
            event.accepted = false;
            confirmClose.open();
        }
    }

    function salvar() {
        for (let i = 0; i < backend.quantidadeJogos; ++i) {
            const linha = jogosRepeater.itemAt(i);
            if (linha)
                linha.commitar();
        }
        const erros = [];
        for (let i = 0; i < backend.quantidadeJogos; ++i) {
            const erro = backend.validarJogo(i);
            if (erro !== "")
                erros.push(qsTr("Game %1").arg(i + 1) + ": " + erro);
        }
        if (erros.length > 0) {
            avisoTexto.text = erros.join("\n");
            aviso.open();
            return;
        }
        backend.salvarJogos();
        win.dirty = false;
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut {
        sequence: "Q"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (win.dirty)
                confirmClose.open();
            else
                Qt.quit();
        }
    }
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !win.helpVisible && !(win.activeFocusItem && win.activeFocusItem.objectName === "dezenasField")
        onActivated: backend.consultar()
    }
    Shortcut { sequences: [StandardKey.Save]; context: Qt.ApplicationShortcut; onActivated: win.salvar() }
    Shortcut {
        sequences: [StandardKey.Undo]
        context: Qt.ApplicationShortcut
        onActivated: {
            const campo = win.activeFocusItem;
            if (campo && campo.undo)
                campo.undo();
        }
    }
    Shortcut {
        sequences: [StandardKey.Redo]
        context: Qt.ApplicationShortcut
        onActivated: {
            const campo = win.activeFocusItem;
            if (campo && campo.redo)
                campo.redo();
        }
    }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 20
            spacing: 14

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: qsTr("Mega-Sena result and check")
                    font.pixelSize: 24
                    font.bold: true
                    Layout.fillWidth: true
                }
                Button { text: qsTr("Help"); onClicked: win.helpVisible = !win.helpVisible }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Button {
                    text: qsTr("Consult result")
                    highlighted: true
                    enabled: !backend.loading
                    onClicked: backend.consultar()
                }
                Button { text: qsTr("Save games"); onClicked: win.salvar() }
                Button { text: qsTr("Restore defaults"); onClicked: confirmRestore.open() }
                BusyIndicator { running: backend.loading; visible: backend.loading }
            }

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: width
                contentHeight: conteudo.implicitHeight

                ColumnLayout {
                    id: conteudo
                    width: parent.width
                    spacing: 16

                    Label {
                        text: qsTr("No result loaded yet.")
                        visible: backend.concurso === ""
                        color: "#aaaaaa"
                        Layout.fillWidth: true
                    }

                    Pane {
                        Layout.fillWidth: true
                        visible: backend.concurso !== ""
                        padding: 18
                        background: Rectangle { color: "#18181b"; radius: theme.radius }
                        ColumnLayout {
                            width: parent.width
                            spacing: 10
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    text: qsTr("Result")
                                    font.pixelSize: 18
                                    font.bold: true
                                    Layout.fillWidth: true
                                }
                                Label { text: qsTr("Contest %1").arg(backend.concurso); font.bold: true }
                            }
                            Label { text: qsTr("Date: %1").arg(backend.dataApuracao) }
                            Label { text: qsTr("Drawn numbers"); font.bold: true }
                            Flow {
                                Layout.fillWidth: true
                                spacing: 8
                                Repeater {
                                    model: backend.dezenas
                                    Rectangle {
                                        width: 48.4
                                        height: 48.4
                                        radius: 24.2
                                        color: theme.accent
                                        border.color: theme.accentForeground
                                        border.width: 1
                                        Label {
                                            anchors.centerIn: parent
                                            text: modelData
                                            color: theme.accentForeground
                                            font.pixelSize: 16
                                            font.bold: true
                                        }
                                    }
                                }
                            }
                            Label { text: qsTr("Prizes"); font.bold: true }
                            Repeater {
                                model: backend.rateios
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { text: modelData.faixa; Layout.preferredWidth: 150 }
                                    Label { text: qsTr("Winners") }
                                    Label { text: modelData.ganhadores; Layout.preferredWidth: 50 }
                                    Label { text: qsTr("Prize") }
                                    Label {
                                        text: modelData.premio
                                        Layout.fillWidth: true
                                        horizontalAlignment: Label.AlignRight
                                    }
                                }
                            }
                            Label { text: qsTr("Estimated next prize: %1").arg(backend.proximoPremio) }
                        }
                    }

                    Pane {
                        Layout.fillWidth: true
                        padding: 18
                        background: Rectangle { color: "#18181b"; radius: theme.radius }
                        ColumnLayout {
                            width: parent.width
                            spacing: 12
                            Label {
                                text: qsTr("Your games")
                                font.pixelSize: 18
                                font.bold: true
                            }
                            Label {
                                text: qsTr("No games yet.")
                                visible: backend.quantidadeJogos === 0
                                color: "#aaaaaa"
                            }
                            Repeater {
                                id: jogosRepeater
                                model: backend.quantidadeJogos
                                RowLayout {
                                    property int indice: modelData
                                    Layout.fillWidth: true

                                    function commitar() {
                                        backend.setJogo(indice, campo.text);
                                    }

                                    Label {
                                        text: qsTr("Game %1").arg(modelData + 1)
                                        Layout.preferredWidth: 90
                                    }
                                    TextField {
                                        id: campo
                                        objectName: "dezenasField"
                                        Layout.fillWidth: true
                                        text: backend.dezenasDoJogo(modelData)
                                        placeholderText: qsTr("Numbers (01 to 60)")
                                        selectByMouse: true
                                        onTextChanged: {
                                            if (!win.carregando)
                                                win.dirty = true;
                                        }
                                        onEditingFinished: backend.setJogo(indice, text)
                                    }
                                    Label {
                                        property var resultado: backend.jogos.length > modelData ? backend.jogos[modelData] : null
                                        text: resultado ? qsTr("%n hit", "", resultado.acertos) +
                                                          (resultado.acertadas ? " · " + resultado.acertadas : "") : "—"
                                        Layout.preferredWidth: 230
                                        wrapMode: Label.Wrap
                                    }
                                    ToolButton {
                                        text: "×"
                                        ToolTip.visible: hovered
                                        ToolTip.text: qsTr("Remove game")
                                        onClicked: {
                                            confirmRemove.indice = modelData;
                                            confirmRemove.open();
                                        }
                                    }
                                }
                            }
                            Button {
                                text: qsTr("Add game")
                                Layout.alignment: Qt.AlignLeft
                                onClicked: backend.adicionarJogo()
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: backend.status
                    Layout.fillWidth: true
                    wrapMode: Label.Wrap
                    color: "#cccccc"
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#cc000000"
        visible: win.helpVisible
        z: 100
        MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }
        Pane {
            anchors.centerIn: parent
            width: Math.min(420, parent.width - 40)
            height: 290
            padding: 24
            background: Rectangle {
                color: "#1c1c20"
                radius: theme.radius
                border.color: theme.accent
            }
            ColumnLayout {
                anchors.fill: parent
                spacing: 12
                Label { text: qsTr("Shortcuts"); font.pixelSize: 20; font.bold: true }
                Label { text: qsTr("Space: consult result") }
                Label { text: qsTr("Ctrl+S: save games") }
                Label { text: qsTr("?: show/hide this help") }
                Label { text: qsTr("Q: quit") }
                Label { text: qsTr("Ctrl+Z / Ctrl+Shift+Z: undo and redo") }
            }
        }
    }

    Dialog {
        id: confirmRestore
        title: qsTr("Restore games")
        standardButtons: Dialog.Cancel | Dialog.Ok
        Label {
            text: qsTr("The current numbers will be replaced by the original ones. Continue?")
            wrapMode: Label.Wrap
        }
        onAccepted: backend.restaurarJogosPadrao()
    }

    Dialog {
        id: confirmRemove
        property int indice: -1
        title: qsTr("Remove game")
        standardButtons: Dialog.Cancel | Dialog.Ok
        Label {
            text: qsTr("Remove game %1?").arg(confirmRemove.indice + 1)
            wrapMode: Label.Wrap
        }
        onAccepted: backend.removerJogo(confirmRemove.indice)
    }

    Dialog {
        id: confirmClose
        title: qsTr("Quit without saving?")
        standardButtons: Dialog.Cancel | Dialog.Yes
        Label {
            text: qsTr("You have unsaved changes. Quit anyway?")
            wrapMode: Label.Wrap
        }
        onAccepted: {
            win.forcarSaida = true;
            Qt.quit();
        }
    }

    Dialog {
        id: aviso
        title: qsTr("Warning")
        standardButtons: Dialog.Ok
        Label { id: avisoTexto; wrapMode: Label.Wrap }
    }
}
