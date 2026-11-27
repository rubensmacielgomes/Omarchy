#include "backend.h"

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QNetworkReply>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <utility>

#include <poppler-qt6.h>

#include "filepicker.h"
#include "googletranslate.h"

namespace {

struct Language {
    const char *code;
    const char *name;
};

// The same short menu as translate.py: the languages a Brazilian engineering
// student is most likely to meet, in the order they usually appear.
const Language kLanguages[] = {
    {"pt", "Português"},          {"en", "Inglês"},          {"es", "Espanhol"},
    {"fr", "Francês"},            {"de", "Alemão"},          {"it", "Italiano"},
    {"nl", "Holandês"},           {"ru", "Russo"},           {"uk", "Ucraniano"},
    {"pl", "Polonês"},            {"sv", "Sueco"},           {"tr", "Turco"},
    {"ar", "Árabe"},              {"hi", "Hindi"},           {"ja", "Japonês"},
    {"ko", "Coreano"},            {"zh-cn", "Chinês simplificado"},
    {"zh-tw", "Chinês tradicional"}, {"el", "Grego"},        {"ro", "Romeno"},
    {"cs", "Tcheco"},             {"da", "Dinamarquês"},     {"fi", "Finlandês"},
    {"no", "Norueguês"},          {"he", "Hebraico"},        {"fa", "Persa"},
    {"id", "Indonésio"},          {"vi", "Vietnamita"},      {"th", "Tailandês"},
};

QString defaultDatabasePath() {
    QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty())
        directory = QDir::homePath() + QStringLiteral("/.local/share/translate-rmg");

    // The app used to be called Academify Tradutor: the first run under the
    // new name copies the old history over instead of starting from zero.
    const QString legacy =
        QDir::homePath() + QStringLiteral("/.local/share/academify-tradutor/historico.db");
    const QString target = directory + QStringLiteral("/historico.db");
    if (!QFileInfo::exists(target) && QFileInfo::exists(legacy)) {
        QDir().mkpath(directory);
        for (const QString &suffix : {QString(), QStringLiteral("-wal"), QStringLiteral("-shm")}) {
            const QString from = legacy + suffix;
            if (QFileInfo::exists(from))
                QFile::copy(from, target + suffix);
        }
    }
    return target;
}

QString defaultVaultPath() {
    const QStringList candidates{
        QDir::homePath() + QStringLiteral("/Documents/Obsidian Vault"),
        QDir::homePath() + QStringLiteral("/Obsidian Vault"),
    };
    for (const QString &candidate : candidates)
        if (QFileInfo(candidate).isDir())
            return candidate;
    return candidates.first();
}

// One request, one event loop: the command-line path has no window to keep
// spinning, and the async path never calls this.
bool fetchBlock(const QString &text, const QString &source, const QString &target,
                GoogleTranslate::Result *result, QString *error) {
    QNetworkAccessManager manager;
    QNetworkReply *reply = manager.post(GoogleTranslate::request(GoogleTranslate::url(source, target)),
                                        GoogleTranslate::body(text));

    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    timeout.setInterval(30000);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
    timeout.start();
    loop.exec();

    if (!reply->isFinished()) {
        reply->abort();
        reply->deleteLater();
        *error = QObject::tr("o serviço não respondeu em 30 segundos");
        return false;
    }
    if (reply->error() != QNetworkReply::NoError) {
        *error = reply->errorString();
        reply->deleteLater();
        return false;
    }

    *result = GoogleTranslate::parse(reply->readAll());
    reply->deleteLater();
    if (result->text.isEmpty()) {
        *error = QObject::tr("o serviço devolveu uma resposta vazia");
        return false;
    }
    return true;
}

}  // namespace

Backend::Backend(const QString &databasePath, const QString &glossaryPath, QObject *parent)
    : QObject(parent),
      m_database(databasePath.isEmpty() ? defaultDatabasePath() : databasePath),
      m_glossary(glossaryPath.isEmpty() ? Glossary::defaultPath() : glossaryPath) {
    m_picker = new FilePicker(this);
    connect(m_picker, &FilePicker::picked, this, [this](const QString &path) { abrirPdf(path); });
    connect(m_picker, &FilePicker::failed, this, &Backend::showMessage);

    QString error;
    if (!m_database.open(&error))
        showMessage(tr("Histórico indisponível: %1").arg(error));
    if (!Glossary::ensureStarterFile(m_glossary.path(), &error))
        showMessage(tr("Glossário indisponível: %1").arg(error));
    m_glossary.reload();

    buildLanguageLists();
    atualizarHistorico();
}

Backend::~Backend() = default;

void Backend::buildLanguageLists() {
    m_origens.clear();
    m_destinos.clear();
    m_origens.append(QVariantMap{{QStringLiteral("code"), QStringLiteral("auto")},
                                 {QStringLiteral("name"), tr("Detectar automaticamente")}});
    for (const Language &language : kLanguages) {
        const QVariantMap item{{QStringLiteral("code"), QString::fromLatin1(language.code)},
                               {QStringLiteral("name"), QString::fromUtf8(language.name)}};
        m_origens.append(item);
        m_destinos.append(item);
    }
}

QString Backend::nomeIdioma(const QString &codigo) const {
    if (codigo.isEmpty())
        return tr("—");
    for (const QVariant &value : m_origens) {
        const QVariantMap item = value.toMap();
        if (item.value(QStringLiteral("code")).toString() == codigo)
            return item.value(QStringLiteral("name")).toString();
    }
    return codigo;
}

void Backend::setOrigem(const QString &code) {
    if (code.isEmpty() || code == m_origem)
        return;
    m_origem = code;
    emit idiomasChanged();
}

void Backend::setDestino(const QString &code) {
    if (code.isEmpty() || code == m_destino)
        return;
    m_destino = code;
    emit idiomasChanged();
}

void Backend::setFiltro(const QString &filter) {
    if (filter == m_filtro)
        return;
    m_filtro = filter;
    emit filtroChanged();
    atualizarHistorico();
}

void Backend::setApenasFavoritos(bool only) {
    if (only == m_apenasFavoritos)
        return;
    m_apenasFavoritos = only;
    emit filtroChanged();
    atualizarHistorico();
}

void Backend::showMessage(const QString &message) {
    m_mensagem = message;
    emit mensagemChanged();
}

void Backend::traduzir(const QString &texto) {
    if (m_ocupado) {
        showMessage(tr("Já existe uma tradução em andamento."));
        return;
    }
    if (texto.trimmed().isEmpty()) {
        showMessage(tr("Digite, cole ou abra um PDF para traduzir."));
        return;
    }
    if (m_origem == m_destino) {
        showMessage(tr("Origem e destino precisam ser diferentes."));
        return;
    }

    m_textoOriginal = texto;
    m_traducao.clear();
    m_detectado.clear();
    m_doCache = false;
    m_falhou = false;
    m_progresso = 0;
    m_segmentos.clear();
    m_fila.clear();
    m_paragrafos.clear();
    emit traducaoChanged();
    emit progressoChanged();

    if (const auto cached = m_database.find(m_origem, m_destino, texto);
        cached && !cached->translated.isEmpty()) {
        m_traducao = cached->translated;
        m_detectado = cached->detected;
        m_textoMascarado = m_glossary.mask(texto);
        m_doCache = true;
        m_ocupado = false;
        emit traducaoChanged();
        emit ocupadoChanged();
        showMessage(tr("Tradução recuperada do histórico, sem gastar requisição."));
        return;
    }

    m_textoMascarado = m_glossary.mask(texto);
    const QStringList partes = splitIntoParagraphs(m_textoMascarado);
    int paragraph = -1;
    for (const QString &parte : partes) {
        if (parte.trimmed().isEmpty()) {
            Segment separator;
            separator.separator = true;
            separator.text = parte;
            m_segmentos.append(separator);
            continue;
        }
        ++paragraph;
        m_paragrafos.append(QStringList());
        const QStringList blocks = splitIntoBlocks(parte);
        for (const QString &block : blocks) {
            Segment segment;
            segment.paragraph = paragraph;
            segment.text = block;
            m_segmentos.append(segment);
        }
    }
    for (int index = 0; index < m_segmentos.size(); ++index)
        if (!m_segmentos.at(index).separator)
            m_fila.append(index);

    if (m_fila.isEmpty()) {
        showMessage(tr("Nada para traduzir depois de aplicar o glossário."));
        return;
    }

    m_indiceBloco = 0;
    m_ocupado = true;
    m_relogio.start();
    emit ocupadoChanged();
    showMessage(tr("Traduzindo %n bloco(s)…", "", m_fila.size()));
    requestNextBlock();
}

void Backend::requestNextBlock() {
    while (m_indiceBloco < m_fila.size() && m_segmentos.at(m_fila.at(m_indiceBloco)).separator)
        ++m_indiceBloco;
    if (m_indiceBloco >= m_fila.size()) {
        finishTranslation();
        return;
    }

    const Segment segment = m_segmentos.at(m_fila.at(m_indiceBloco));
    const int feito = m_indiceBloco;
    m_progresso = m_fila.isEmpty() ? 0 : (feito * 100) / m_fila.size();
    emit progressoChanged();
    showMessage(tr("Traduzindo bloco %1 de %2…").arg(feito + 1).arg(m_fila.size()));

    QNetworkReply *reply = m_network.post(
        GoogleTranslate::request(GoogleTranslate::url(m_origem, m_destino)),
        GoogleTranslate::body(segment.text));
    connect(reply, &QNetworkReply::finished, this, [this, reply, segment] {
        reply->deleteLater();
        if (m_falhou)
            return;

        if (reply->error() != QNetworkReply::NoError) {
            handleFailure(reply->errorString());
            return;
        }

        const GoogleTranslate::Result result = GoogleTranslate::parse(reply->readAll());
        if (result.text.isEmpty()) {
            handleFailure(tr("O serviço devolveu uma resposta vazia."));
            return;
        }

        if (segment.paragraph >= 0 && segment.paragraph < m_paragrafos.size())
            m_paragrafos[segment.paragraph].append(result.text);
        if (m_detectado.isEmpty() && !result.detected.isEmpty())
            m_detectado = result.detected;

        ++m_indiceBloco;
        requestNextBlock();
    });
}

void Backend::finishTranslation() {
    QStringList saida;
    QSet<int> escritos;
    for (const Segment &segment : m_segmentos) {
        if (segment.separator) {
            saida.append(segment.text);
            continue;
        }
        if (escritos.contains(segment.paragraph))
            continue;
        escritos.insert(segment.paragraph);
        saida.append(m_paragrafos.value(segment.paragraph).join(QLatin1Char(' ')));
    }

    m_traducao = m_glossary.unmask(saida.join(QString()), m_destino.startsWith(QStringLiteral("pt")));
    if (m_detectado.isEmpty() && m_origem != QStringLiteral("auto"))
        m_detectado = m_origem;
    m_doCache = false;
    m_ocupado = false;
    m_progresso = 100;
    m_database.save(m_origem, m_destino, m_textoOriginal, m_traducao, m_detectado);
    emit traducaoChanged();
    emit ocupadoChanged();
    emit progressoChanged();
    atualizarHistorico();
    showMessage(tr("Traduzido em %1 s.").arg(m_relogio.elapsed() / 1000.0, 0, 'f', 1));
}

void Backend::handleFailure(const QString &error) {
    m_falhou = true;
    m_ocupado = false;
    m_progresso = 0;
    emit ocupadoChanged();
    emit progressoChanged();
    showMessage(tr("Falha na tradução: %1. Verifique a conexão com a internet.").arg(error));
}

void Backend::copiarResultado() {
    if (m_traducao.isEmpty()) {
        showMessage(tr("Não há tradução para copiar."));
        return;
    }
    QGuiApplication::clipboard()->setText(m_traducao);
    showMessage(tr("Tradução copiada."));
}

void Backend::limpar() {
    m_traducao.clear();
    m_detectado.clear();
    m_textoOriginal.clear();
    m_textoMascarado.clear();
    m_doCache = false;
    m_progresso = 0;
    emit traducaoChanged();
    emit progressoChanged();
    emit textoParaEditor(QString());
    showMessage(tr("Tela limpa."));
}

void Backend::atualizarHistorico() {
    m_historico.clear();
    for (const Database::Entry &entry : m_database.history(m_filtro, m_apenasFavoritos)) {
        m_historico.append(QVariantMap{
            {QStringLiteral("id"), entry.id},
            {QStringLiteral("source"), entry.source},
            {QStringLiteral("translated"), entry.translated},
            {QStringLiteral("detected"), nomeIdioma(entry.detected)},
            {QStringLiteral("used"),
             QDateTime::fromSecsSinceEpoch(entry.used).toString(QStringLiteral("dd/MM/yyyy HH:mm"))},
            {QStringLiteral("favorite"), entry.favorite},
        });
    }
    emit historicoChanged();
}

void Backend::abrirHistorico(int id) {
    const auto entry = m_database.byId(id);
    if (!entry)
        return;
    m_textoOriginal = entry->source;
    m_textoMascarado = m_glossary.mask(entry->source);
    m_traducao = entry->translated;
    m_detectado = entry->detected;
    m_doCache = true;
    emit textoParaEditor(entry->source);
    emit traducaoChanged();
    showMessage(tr("Entrada do histórico aberta."));
}

void Backend::alternarFavorito(int id) {
    m_database.toggleFavorite(id);
    atualizarHistorico();
}

void Backend::recarregarGlossario() {
    m_glossary.reload();
    emit glossarioChanged();
    showMessage(tr("Glossário recarregado: %n termo(s).", "", m_glossary.count()));
}

void Backend::abrirGlossario() {
    if (!QProcess::startDetached(QStringLiteral("xdg-open"), {m_glossary.path()}))
        showMessage(tr("Não foi possível abrir o glossário em %1.").arg(m_glossary.path()));
}

void Backend::exportarObsidian(const QString &titulo) {
    if (m_traducao.trimmed().isEmpty()) {
        showMessage(tr("Traduza alguma coisa antes de salvar no Obsidian."));
        return;
    }

    const QString vault = defaultVaultPath();
    const QString folder = vault + QStringLiteral("/Traduções");
    if (!QDir().mkpath(folder)) {
        showMessage(tr("Não foi possível criar a pasta %1.").arg(folder));
        return;
    }

    QString title = titulo.trimmed();
    if (title.isEmpty()) {
        const QStringList lines = m_textoOriginal.split(QLatin1Char('\n'));
        for (const QString &line : lines) {
            if (!line.trimmed().isEmpty()) {
                title = line.trimmed();
                break;
            }
        }
    }
    title.remove(QRegularExpression(QStringLiteral("^#+\\s*")));
    if (title.size() > 70)
        title = title.left(70).trimmed() + QStringLiteral("…");
    if (title.isEmpty())
        title = tr("Tradução");

    QString slug = title;
    slug.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|#^\\[\\]{}]")), QStringLiteral(" "));
    slug = slug.simplified();
    if (slug.size() > 80)
        slug = slug.left(80).trimmed();
    if (slug.isEmpty())
        slug = tr("Tradução");

    QString file = folder + QLatin1Char('/') + slug + QStringLiteral(".md");
    int counter = 2;
    while (QFileInfo::exists(file)) {
        file = folder + QLatin1Char('/') + slug + QLatin1Char(' ') + QString::number(counter++)
               + QStringLiteral(".md");
    }

    QString escaped = title;
    escaped.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    escaped.replace(QLatin1Char('"'), QStringLiteral("\\\""));

    QStringList lines;
    lines << QStringLiteral("---")
          << QStringLiteral("titulo: \"%1\"").arg(escaped)
          << QStringLiteral("idiomas: \"%1 -> %2\"").arg(nomeIdioma(m_origem), nomeIdioma(m_destino))
          << QStringLiteral("detectado: \"%1\"").arg(nomeIdioma(m_detectado))
          << QStringLiteral("criado: %1").arg(QDateTime::currentDateTime().toString(
                 QStringLiteral("yyyy-MM-dd HH:mm")))
          << QStringLiteral("fonte: translate-rmg")
          << QStringLiteral("---")
          << QString()
          << QStringLiteral("# %1").arg(title)
          << QString()
          << QStringLiteral("## Original")
          << QString();
    for (const QString &line : m_textoOriginal.split(QLatin1Char('\n')))
        lines << (line.isEmpty() ? QStringLiteral(">") : QStringLiteral("> ") + line);
    lines << QString() << QStringLiteral("## Tradução") << QString();
    for (const QString &line : m_traducao.split(QLatin1Char('\n')))
        lines << line;

    const QStringList used = m_glossary.usedTerms(m_textoMascarado);
    if (!used.isEmpty()) {
        lines << QString() << QStringLiteral("## Termos do glossário") << QString();
        const QList<Glossary::Entry> entries = m_glossary.entries();
        for (const QString &term : used) {
            for (const Glossary::Entry &entry : entries) {
                if (entry.term.compare(term, Qt::CaseInsensitive) == 0) {
                    lines << QStringLiteral("- **%1** — %2").arg(entry.term, entry.translation);
                    break;
                }
            }
        }
    }

    QFile output(file);
    if (!output.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        showMessage(tr("Não foi possível gravar %1: %2").arg(file, output.errorString()));
        return;
    }
    output.write(lines.join(QLatin1Char('\n')).toUtf8());
    output.write("\n");
    output.close();

    m_ultimoExport = file;
    emit exportChanged();
    showMessage(tr("Nota salva no Obsidian: %1").arg(file));
}

void Backend::abrirPdfDialogo() {
    m_picker->pickPdf();
}

bool Backend::abrirPdf(const QString &path) {
    std::unique_ptr<Poppler::Document> document(Poppler::Document::load(path));
    if (!document) {
        showMessage(tr("Não foi possível abrir o PDF %1.").arg(path));
        return false;
    }
    if (document->isLocked()) {
        showMessage(tr("O PDF %1 está protegido por senha.").arg(QFileInfo(path).fileName()));
        return false;
    }

    const int total = document->numPages();
    m_pdfDocument = std::shared_ptr<void>(document.release(), [](void *pointer) {
        delete static_cast<Poppler::Document *>(pointer);
    });
    m_pdfPath = path;
    m_pdfTitulo = QFileInfo(path).completeBaseName();
    m_pdfTotal = total;
    m_pdfPagina = 0;
    refreshPdfPage();
    emit pdfChanged();
    showMessage(tr("PDF aberto: %1 (%n página(s)).", "", m_pdfTotal).arg(m_pdfTitulo));
    return true;
}

void Backend::refreshPdfPage() {
    auto *document = static_cast<Poppler::Document *>(m_pdfDocument.get());
    if (!document) {
        m_pdfTexto.clear();
        emit pdfTextoChanged();
        return;
    }
    std::unique_ptr<Poppler::Page> page(document->page(m_pdfPagina));
    m_pdfTexto = page ? page->text(QRectF(), Poppler::Page::PhysicalLayout) : QString();
    emit pdfTextoChanged();
}

void Backend::irParaPagina(int pagina) {
    if (m_pdfTotal <= 0)
        return;
    const int destino = qBound(0, pagina, m_pdfTotal - 1);
    if (destino == m_pdfPagina)
        return;
    m_pdfPagina = destino;
    refreshPdfPage();
    emit pdfChanged();
}

void Backend::usarPaginaComoTexto() {
    if (m_pdfTexto.trimmed().isEmpty()) {
        showMessage(tr("Esta página não tem texto extraível; pode ser uma imagem."));
        return;
    }
    emit textoParaEditor(m_pdfTexto);
    showMessage(tr("Texto da página %1 copiado para o editor.").arg(m_pdfPagina + 1));
}

void Backend::trocarIdiomas() {
    if (m_origem == QStringLiteral("auto")) {
        m_origem = m_destino;
        m_destino = m_origem == QStringLiteral("pt") ? QStringLiteral("en") : QStringLiteral("pt");
    } else {
        std::swap(m_origem, m_destino);
    }
    emit idiomasChanged();
}

QString Backend::captureSelection() const {
    auto run = [](const QStringList &arguments) {
        QProcess process;
        process.start(QStringLiteral("wl-paste"), arguments);
        if (!process.waitForFinished(1500))
            return QString();
        return QString::fromUtf8(process.readAllStandardOutput());
    };

    QString selection = run({QStringLiteral("--primary"), QStringLiteral("--no-newline")}).trimmed();
    if (selection.isEmpty())
        selection = run({QStringLiteral("--clipboard"), QStringLiteral("--no-newline")}).trimmed();
    return selection;
}

void Backend::prepararSelecao() {
    m_textoInicial = captureSelection();
    if (m_textoInicial.isEmpty()) {
        showMessage(tr("Nenhum texto selecionado. Selecione um trecho e use o atalho de novo."));
        return;
    }
    emit textoInicialChanged();
    emit textoParaEditor(m_textoInicial);
    traduzir(m_textoInicial);
}

bool Backend::traduzirAgora(const QString &texto, const QString &origem, const QString &destino,
                            QString *saida, QString *detectado, QString *erro) {
    auto fail = [erro](const QString &message) {
        if (erro)
            *erro = message;
        return false;
    };

    if (texto.trimmed().isEmpty())
        return fail(tr("Nenhum texto para traduzir."));
    if (origem == destino)
        return fail(tr("Origem e destino precisam ser diferentes."));

    if (const auto cached = m_database.find(origem, destino, texto);
        cached && !cached->translated.isEmpty()) {
        if (saida)
            *saida = cached->translated;
        if (detectado)
            *detectado = cached->detected;
        return true;
    }

    Glossary glossary(m_glossary.path());
    glossary.reload();
    const QString masked = glossary.mask(texto);
    const QStringList partes = splitIntoParagraphs(masked);
    QStringList translatedParts;
    QString detected;

    for (const QString &parte : partes) {
        if (parte.trimmed().isEmpty()) {
            translatedParts.append(parte);
            continue;
        }
        QStringList pieces;
        for (const QString &block : splitIntoBlocks(parte)) {
            GoogleTranslate::Result result;
            if (!fetchBlock(block, origem, destino, &result, erro))
                return false;
            pieces.append(result.text);
            if (detected.isEmpty())
                detected = result.detected;
        }
        translatedParts.append(pieces.join(QLatin1Char(' ')));
    }

    const QString translated =
        glossary.unmask(translatedParts.join(QString()), destino.startsWith(QStringLiteral("pt")));
    if (detected.isEmpty() && origem != QStringLiteral("auto"))
        detected = origem;

    m_database.save(origem, destino, texto, translated, detected);
    if (saida)
        *saida = translated;
    if (detectado)
        *detectado = detected;
    return true;
}
