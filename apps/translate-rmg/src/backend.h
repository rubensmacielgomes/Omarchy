#pragma once

#include <memory>

#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantList>
#include <QVector>

#include "database.h"
#include "glossary.h"

class FilePicker;
class QNetworkReply;

// The app's state and work: languages, translation queue, cache, history,
// glossary, PDF page text and Obsidian export. QML only draws it.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList origens READ origens CONSTANT)
    Q_PROPERTY(QVariantList destinos READ destinos CONSTANT)
    Q_PROPERTY(QString origem READ origem WRITE setOrigem NOTIFY idiomasChanged)
    Q_PROPERTY(QString destino READ destino WRITE setDestino NOTIFY idiomasChanged)
    Q_PROPERTY(QString traducao READ traducao NOTIFY traducaoChanged)
    Q_PROPERTY(QString detectado READ detectado NOTIFY traducaoChanged)
    Q_PROPERTY(QString mensagem READ mensagem NOTIFY mensagemChanged)
    Q_PROPERTY(bool ocupado READ ocupado NOTIFY ocupadoChanged)
    Q_PROPERTY(int progresso READ progresso NOTIFY progressoChanged)
    Q_PROPERTY(bool doCache READ doCache NOTIFY traducaoChanged)
    Q_PROPERTY(QVariantList historico READ historico NOTIFY historicoChanged)
    Q_PROPERTY(QString filtro READ filtro WRITE setFiltro NOTIFY filtroChanged)
    Q_PROPERTY(bool apenasFavoritos READ apenasFavoritos WRITE setApenasFavoritos NOTIFY filtroChanged)
    Q_PROPERTY(QString glossarioPath READ glossarioPath NOTIFY glossarioChanged)
    Q_PROPERTY(int glossarioTermos READ glossarioTermos NOTIFY glossarioChanged)
    Q_PROPERTY(QString pdfTitulo READ pdfTitulo NOTIFY pdfChanged)
    Q_PROPERTY(int pdfPagina READ pdfPagina NOTIFY pdfChanged)
    Q_PROPERTY(int pdfTotal READ pdfTotal NOTIFY pdfChanged)
    Q_PROPERTY(QString pdfTexto READ pdfTexto NOTIFY pdfTextoChanged)
    Q_PROPERTY(QString textoInicial READ textoInicial NOTIFY textoInicialChanged)
    Q_PROPERTY(QString ultimoExport READ ultimoExport NOTIFY exportChanged)

public:
    explicit Backend(const QString &databasePath = {}, const QString &glossaryPath = {},
                     QObject *parent = nullptr);
    ~Backend() override;

    QVariantList origens() const { return m_origens; }
    QVariantList destinos() const { return m_destinos; }
    QString origem() const { return m_origem; }
    QString destino() const { return m_destino; }
    void setOrigem(const QString &code);
    void setDestino(const QString &code);

    QString traducao() const { return m_traducao; }
    QString detectado() const { return m_detectado; }
    QString mensagem() const { return m_mensagem; }
    bool ocupado() const { return m_ocupado; }
    int progresso() const { return m_progresso; }
    bool doCache() const { return m_doCache; }
    QVariantList historico() const { return m_historico; }
    QString filtro() const { return m_filtro; }
    void setFiltro(const QString &filter);
    bool apenasFavoritos() const { return m_apenasFavoritos; }
    void setApenasFavoritos(bool only);
    QString glossarioPath() const { return m_glossary.path(); }
    int glossarioTermos() const { return m_glossary.count(); }
    QString pdfTitulo() const { return m_pdfTitulo; }
    int pdfPagina() const { return m_pdfPagina; }
    int pdfTotal() const { return m_pdfTotal; }
    QString pdfTexto() const { return m_pdfTexto; }
    QString textoInicial() const { return m_textoInicial; }
    QString ultimoExport() const { return m_ultimoExport; }

    Q_INVOKABLE QString nomeIdioma(const QString &codigo) const;
    Q_INVOKABLE void traduzir(const QString &texto);
    Q_INVOKABLE void copiarResultado();
    Q_INVOKABLE void limpar();
    Q_INVOKABLE void atualizarHistorico();
    Q_INVOKABLE void abrirHistorico(int id);
    Q_INVOKABLE void alternarFavorito(int id);
    Q_INVOKABLE void exportarObsidian(const QString &titulo = {});
    Q_INVOKABLE void recarregarGlossario();
    Q_INVOKABLE void abrirGlossario();
    Q_INVOKABLE void abrirPdfDialogo();
    Q_INVOKABLE bool abrirPdf(const QString &path);
    Q_INVOKABLE void irParaPagina(int pagina);
    Q_INVOKABLE void usarPaginaComoTexto();
    Q_INVOKABLE void trocarIdiomas();
    Q_INVOKABLE void prepararSelecao();

    // Command-line entry points: no window, no event loop of its own.
    bool traduzirAgora(const QString &texto, const QString &origem, const QString &destino,
                       QString *saida, QString *detectado, QString *erro);

signals:
    void idiomasChanged();
    void traducaoChanged();
    void mensagemChanged();
    void ocupadoChanged();
    void progressoChanged();
    void historicoChanged();
    void filtroChanged();
    void glossarioChanged();
    void pdfChanged();
    void pdfTextoChanged();
    void textoInicialChanged();
    void exportChanged();
    void textoParaEditor(const QString &texto);

private:
    struct Segment {
        bool separator = false;
        int paragraph = -1;
        QString text;
    };

    void buildLanguageLists();
    void showMessage(const QString &message);
    void finishTranslation();
    void requestNextBlock();
    void handleFailure(const QString &error);
    void refreshPdfPage();
    QString captureSelection() const;

    Database m_database;
    Glossary m_glossary;
    FilePicker *m_picker = nullptr;
    QNetworkAccessManager m_network;

    QVariantList m_origens;
    QVariantList m_destinos;
    QString m_origem = QStringLiteral("auto");
    QString m_destino = QStringLiteral("pt");

    QString m_traducao;
    QString m_detectado;
    QString m_mensagem;
    bool m_ocupado = false;
    int m_progresso = 0;
    bool m_doCache = false;

    QVariantList m_historico;
    QString m_filtro;
    bool m_apenasFavoritos = false;

    QString m_textoOriginal;
    QString m_textoMascarado;
    QVector<Segment> m_segmentos;
    QVector<int> m_fila;
    QVector<QStringList> m_paragrafos;
    int m_indiceBloco = 0;
    bool m_falhou = false;
    QElapsedTimer m_relogio;

    QString m_pdfPath;
    QString m_pdfTitulo;
    int m_pdfPagina = 0;
    int m_pdfTotal = 0;
    QString m_pdfTexto;
    std::shared_ptr<void> m_pdfDocument;

    QString m_textoInicial;
    QString m_ultimoExport;
};
