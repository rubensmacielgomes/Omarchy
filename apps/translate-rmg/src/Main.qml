import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1180
    height: 800
    minimumWidth: 900
    minimumHeight: 600
    visible: true
    title: qsTr("Translate RMG")
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false

    Component.onCompleted: {
        if (backend.textoInicial.length > 0)
            editor.text = backend.textoInicial
    }

    Shortcut {
        sequence: "Ctrl+Return"
        context: Qt.ApplicationShortcut
        onActivated: {
            if (editor.text.trim().length > 0 && !backend.ocupado)
                backend.traduzir(editor.text)
        }
    }
    Shortcut {
        sequence: "Ctrl+O"
        context: Qt.ApplicationShortcut
        onActivated: backend.abrirPdfDialogo()
    }
    Shortcut {
        sequence: "Ctrl+Shift+O"
        context: Qt.ApplicationShortcut
        onActivated: backend.abrirPdfDialogo()
    }
    Shortcut {
        sequence: "Ctrl+H"
        context: Qt.ApplicationShortcut
        onActivated: historyDrawer.visible ? historyDrawer.close() : historyDrawer.open()
    }
    Shortcut {
        sequence: "Ctrl+Shift+C"
        context: Qt.ApplicationShortcut
        onActivated: backend.copiarResultado()
    }
    Shortcut {
        sequence: "Ctrl+S"
        context: Qt.ApplicationShortcut
        onActivated: backend.exportarObsidian("")
    }
    Shortcut {
        sequence: "Ctrl+L"
        context: Qt.ApplicationShortcut
        onActivated: {
            editor.text = ""
            backend.limpar()
        }
    }
    Shortcut {
        sequence: "F1"
        context: Qt.ApplicationShortcut
        onActivated: win.helpVisible = !win.helpVisible
    }
    Shortcut {
        sequence: "Ctrl+Q"
        context: Qt.ApplicationShortcut
        onActivated: Qt.quit()
    }

    Connections {
        target: backend
        function onTextoParaEditor(texto) {
            editor.text = texto
            editor.cursorPosition = 0
            editor.forceActiveFocus()
        }
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 64
                color: "#141417"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 16
                    spacing: 10

                    Rectangle {
                        width: 6
                        height: 28
                        radius: 3
                        color: theme.accent
                    }

                    ColumnLayout {
                        spacing: 0
                        Label {
                            text: qsTr("Translate RMG")
                            font.pixelSize: 18
                            font.bold: true
                        }
                        Label {
                            text: qsTr("Tradutor técnico")
                            font.pixelSize: 11
                            color: "#8b8b95"
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Label {
                        text: qsTr("De")
                        color: "#8b8b95"
                        font.pixelSize: 12
                    }

                    ComboBox {
                        id: fromBox
                        Layout.preferredWidth: 210
                        model: backend.origens
                        textRole: "name"

                        function syncIndex() {
                            for (let i = 0; i < backend.origens.length; ++i) {
                                if (backend.origens[i].code === backend.origem) {
                                    currentIndex = i
                                    return
                                }
                            }
                        }

                        Component.onCompleted: syncIndex()
                        onActivated: (index) => backend.origem = backend.origens[index].code

                        Connections {
                            target: backend
                            function onIdiomasChanged() { fromBox.syncIndex() }
                        }
                    }

                    ToolButton {
                        text: "⇄"
                        font.pixelSize: 16
                        onClicked: backend.trocarIdiomas()
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Trocar origem e destino")
                    }

                    Label {
                        text: qsTr("Para")
                        color: "#8b8b95"
                        font.pixelSize: 12
                    }

                    ComboBox {
                        id: toBox
                        Layout.preferredWidth: 210
                        model: backend.destinos
                        textRole: "name"

                        function syncIndex() {
                            for (let i = 0; i < backend.destinos.length; ++i) {
                                if (backend.destinos[i].code === backend.destino) {
                                    currentIndex = i
                                    return
                                }
                            }
                        }

                        Component.onCompleted: syncIndex()
                        onActivated: (index) => backend.destino = backend.destinos[index].code

                        Connections {
                            target: backend
                            function onIdiomasChanged() { toBox.syncIndex() }
                        }
                    }

                    Rectangle {
                        width: 1
                        height: 26
                        color: "#2a2a32"
                    }

                    ToolButton {
                        text: qsTr("Abrir PDF")
                        font.pixelSize: 12
                        onClicked: backend.abrirPdfDialogo()
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Abrir um PDF (Ctrl+O ou Ctrl+Shift+O)")
                    }

                    ToolButton {
                        text: qsTr("Histórico")
                        font.pixelSize: 12
                        onClicked: historyDrawer.open()
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Histórico e favoritos (Ctrl+H)")
                    }

                    ToolButton {
                        text: "?"
                        font.pixelSize: 15
                        onClicked: win.helpVisible = !win.helpVisible
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Ajuda (F1)")
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 1
                color: theme.accent
                opacity: 0.35
            }

            SplitView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                orientation: Qt.Horizontal

                handle: Rectangle {
                    implicitWidth: 1
                    implicitHeight: 1
                    color: "#26262c"
                }

                Pane {
                    SplitView.preferredWidth: win.width * 0.52
                    SplitView.minimumWidth: 340
                    padding: 0

                    background: Rectangle { color: "#121214" }

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 46
                            color: "transparent"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 18
                                anchors.rightMargin: 12
                                spacing: 8

                                Label {
                                    text: qsTr("Original")
                                    font.bold: true
                                }

                                Label {
                                    text: editor.text.length > 0
                                          ? qsTr("%1 caracteres").arg(editor.text.length)
                                          : qsTr("cole, digite ou abra um PDF")
                                    color: "#777782"
                                    font.pixelSize: 11
                                }

                                Item { Layout.fillWidth: true }

                                RowLayout {
                                    visible: backend.pdfTotal > 0
                                    spacing: 2

                                    ToolButton {
                                        text: "◀"
                                        font.pixelSize: 11
                                        enabled: backend.pdfPagina > 0
                                        onClicked: backend.irParaPagina(backend.pdfPagina - 1)
                                    }

                                    Label {
                                        text: qsTr("%1 / %2").arg(backend.pdfPagina + 1).arg(backend.pdfTotal)
                                        font.pixelSize: 11
                                        color: "#9a9aa4"
                                    }

                                    ToolButton {
                                        text: "▶"
                                        font.pixelSize: 11
                                        enabled: backend.pdfPagina < backend.pdfTotal - 1
                                        onClicked: backend.irParaPagina(backend.pdfPagina + 1)
                                    }

                                    Button {
                                        text: qsTr("Usar página")
                                        font.pixelSize: 11
                                        onClicked: {
                                            editor.text = backend.pdfTexto
                                            backend.traduzir(editor.text)
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: "#222228"
                        }

                        ScrollView {
                            id: sourceScroll
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true

                            TextArea {
                                id: editor
                                width: sourceScroll.availableWidth
                                placeholderText: qsTr("Cole aqui o trecho do livro, digite uma frase ou abra um PDF…")
                                wrapMode: TextArea.Wrap
                                selectByMouse: true
                                font.pixelSize: 15
                                leftPadding: 18
                                rightPadding: 18
                                topPadding: 14
                                bottomPadding: 14
                                background: Rectangle { color: "transparent" }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 58
                            color: "#141417"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 18
                                anchors.rightMargin: 12
                                spacing: 8

                                Label {
                                    Layout.fillWidth: true
                                    text: backend.pdfTotal > 0
                                          ? backend.pdfTitulo
                                          : qsTr("Ctrl+Enter traduz")
                                    color: "#777782"
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }

                                Button {
                                    text: qsTr("Limpar")
                                    flat: true
                                    onClicked: {
                                        editor.text = ""
                                        backend.limpar()
                                    }
                                }

                                Button {
                                    text: qsTr("Traduzir")
                                    highlighted: true
                                    enabled: !backend.ocupado && editor.text.trim().length > 0
                                    onClicked: backend.traduzir(editor.text)
                                }
                            }
                        }
                    }
                }

                Pane {
                    SplitView.fillWidth: true
                    SplitView.minimumWidth: 340
                    padding: 0

                    background: Rectangle { color: "#101013" }

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 0

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 46
                            color: "transparent"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 18
                                anchors.rightMargin: 12
                                spacing: 8

                                Label {
                                    text: qsTr("Tradução")
                                    font.bold: true
                                }

                                Label {
                                    text: backend.detectado.length > 0
                                          ? qsTr("detectado: %1").arg(backend.nomeIdioma(backend.detectado))
                                          : qsTr("para %1").arg(backend.nomeIdioma(backend.destino))
                                    color: "#777782"
                                    font.pixelSize: 11
                                }

                                Rectangle {
                                    visible: backend.doCache
                                    width: visible ? cacheLabel.implicitWidth + 14 : 0
                                    height: 18
                                    radius: 9
                                    color: "#1f2b1f"

                                    Label {
                                        id: cacheLabel
                                        anchors.centerIn: parent
                                        text: qsTr("cache")
                                        font.pixelSize: 10
                                        color: "#9fd39f"
                                    }
                                }

                                Item { Layout.fillWidth: true }

                                BusyIndicator {
                                    running: backend.ocupado
                                    visible: backend.ocupado
                                    implicitWidth: 24
                                    implicitHeight: 24
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: "#222228"
                        }

                        ScrollView {
                            id: resultScroll
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true

                            TextArea {
                                id: result
                                width: resultScroll.availableWidth
                                text: backend.traducao
                                readOnly: true
                                wrapMode: TextArea.Wrap
                                selectByMouse: true
                                font.pixelSize: 15
                                leftPadding: 18
                                rightPadding: 18
                                topPadding: 14
                                bottomPadding: 14
                                placeholderText: qsTr("A tradução aparece aqui.")
                                background: Rectangle { color: "transparent" }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 58
                            color: "#141417"

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 18
                                anchors.rightMargin: 12
                                spacing: 8

                                Label {
                                    Layout.fillWidth: true
                                    text: backend.ultimoExport.length > 0
                                          ? qsTr("última nota: %1").arg(backend.ultimoExport)
                                          : ""
                                    color: "#777782"
                                    font.pixelSize: 10
                                    elide: Text.ElideMiddle
                                }

                                Button {
                                    text: qsTr("Copiar")
                                    flat: true
                                    enabled: backend.traducao.length > 0
                                    onClicked: backend.copiarResultado()
                                }

                                Button {
                                    text: qsTr("Salvar no Obsidian")
                                    highlighted: true
                                    enabled: backend.traducao.length > 0
                                    onClicked: backend.exportarObsidian("")
                                }
                            }
                        }
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 34
                color: "#0c0c0e"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 18
                    anchors.rightMargin: 16
                    spacing: 10

                    Label {
                        Layout.fillWidth: true
                        text: backend.mensagem.length > 0
                              ? backend.mensagem
                              : qsTr("Pronto. Selecione um trecho, cole ou abra um PDF.")
                        color: "#9a9aa4"
                        font.pixelSize: 11
                        elide: Text.ElideRight
                    }

                    ProgressBar {
                        visible: backend.ocupado
                        value: backend.progresso / 100
                        implicitWidth: 120
                        implicitHeight: 4
                    }

                    Label {
                        text: qsTr("Glossário: %1 termos").arg(backend.glossarioTermos)
                        color: "#777782"
                        font.pixelSize: 11

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: backend.abrirGlossario()
                        }

                        ToolTip.visible: toolTipArea.hovered
                        ToolTip.text: backend.glossarioPath

                        HoverHandler {
                            id: toolTipArea
                        }
                    }

                    ToolButton {
                        text: "↻"
                        font.pixelSize: 12
                        implicitWidth: 24
                        implicitHeight: 24
                        onClicked: backend.recarregarGlossario()
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Recarregar o glossário depois de editar")
                    }
                }
            }
        }
    }

    Drawer {
        id: historyDrawer
        edge: Qt.RightEdge
        width: Math.min(430, win.width * 0.5)
        height: win.height
        modal: false

        background: Rectangle { color: "#16161a" }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 10

            RowLayout {
                Layout.fillWidth: true

                ColumnLayout {
                    spacing: 0
                    Label {
                        text: qsTr("Histórico")
                        font.pixelSize: 18
                        font.bold: true
                    }
                    Label {
                        text: qsTr("Tudo que já foi traduzido fica aqui, mesmo sem internet.")
                        color: "#777782"
                        font.pixelSize: 11
                    }
                }

                Item { Layout.fillWidth: true }

                ToolButton {
                    text: "✕"
                    onClicked: historyDrawer.close()
                }
            }

            TextField {
                id: filterField
                Layout.fillWidth: true
                placeholderText: qsTr("Buscar no histórico…")
                onTextChanged: backend.filtro = text
            }

            CheckBox {
                text: qsTr("Só favoritos")
                checked: backend.apenasFavoritos
                onToggled: backend.apenasFavoritos = checked
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "transparent"
                clip: true

                ListView {
                    id: historyList
                    anchors.fill: parent
                    model: backend.historico
                    spacing: 6
                    clip: true

                    delegate: Rectangle {
                        id: card
                        width: historyList.width
                        height: 88
                        radius: 6
                        color: cardHover.hovered ? "#202027" : "#1a1a1f"
                        border.color: "#26262c"
                        border.width: 1

                        HoverHandler { id: cardHover }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 2

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.detected + "  ·  " + modelData.used
                                    color: "#777782"
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                }

                                ToolButton {
                                    text: modelData.favorite ? "★" : "☆"
                                    font.pixelSize: 13
                                    implicitWidth: 26
                                    implicitHeight: 26
                                    onClicked: backend.alternarFavorito(modelData.id)
                                }
                            }

                            Label {
                                Layout.fillWidth: true
                                text: modelData.source
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: modelData.translated
                                color: "#9a9aa4"
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }

                        TapHandler {
                            onTapped: {
                                backend.abrirHistorico(modelData.id)
                                historyDrawer.close()
                            }
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: historyList.count === 0
                    text: qsTr("Nada no histórico ainda.")
                    color: "#666670"
                }
            }

            Label {
                text: qsTr("%1 entrada(s)").arg(historyList.count)
                color: "#777782"
                font.pixelSize: 11
            }
        }
    }

    Popup {
        id: helpPopup
        visible: win.helpVisible
        modal: true
        anchors.centerIn: parent
        width: Math.min(620, win.width - 80)
        padding: 24
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        onClosed: win.helpVisible = false

        background: Rectangle {
            color: "#17171b"
            radius: 10
            border.color: "#2a2a32"
            border.width: 1
        }

        contentItem: ColumnLayout {
            spacing: 8

            Label {
                text: qsTr("Atalhos e uso")
                font.pixelSize: 18
                font.bold: true
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 18
                rowSpacing: 6

                Label { text: qsTr("Ctrl+Enter"); color: theme.accent; font.bold: true }
                Label { text: qsTr("traduzir o texto do editor"); Layout.fillWidth: true }

                Label { text: qsTr("Ctrl+O"); color: theme.accent; font.bold: true }
                Label { text: qsTr("abrir um PDF e usar a página atual"); Layout.fillWidth: true }

                Label { text: qsTr("Ctrl+H"); color: theme.accent; font.bold: true }
                Label { text: qsTr("histórico, busca e favoritos"); Layout.fillWidth: true }

                Label { text: qsTr("Ctrl+Shift+C"); color: theme.accent; font.bold: true }
                Label { text: qsTr("copiar a tradução"); Layout.fillWidth: true }

                Label { text: qsTr("Ctrl+S"); color: theme.accent; font.bold: true }
                Label { text: qsTr("salvar uma nota no Obsidian"); Layout.fillWidth: true }

                Label { text: qsTr("Ctrl+L"); color: theme.accent; font.bold: true }
                Label { text: qsTr("limpar o editor e o resultado"); Layout.fillWidth: true }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                Layout.topMargin: 6
                color: "#2a2a32"
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("O texto traduzido é guardado no histórico. O glossário fica em um arquivo Markdown do seu vault do Obsidian e é relido quando você quiser.")
                wrapMode: Text.Wrap
                color: "#9a9aa4"
                font.pixelSize: 12
            }

            Label {
                Layout.fillWidth: true
                text: backend.glossarioPath
                wrapMode: Text.WrapAnywhere
                color: "#777782"
                font.pixelSize: 10
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6

                Button {
                    text: qsTr("Abrir glossário")
                    flat: true
                    onClicked: backend.abrirGlossario()
                }

                Item { Layout.fillWidth: true }

                Button {
                    text: qsTr("Fechar")
                    highlighted: true
                    onClicked: win.helpVisible = false
                }
            }
        }
    }
}
