#include "backend.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QLocale>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QSslError>
#include <QUrl>

namespace {
constexpr auto kUrl = "https://servicebus2.caixa.gov.br/portaldeloterias/api/megasena";
constexpr auto kUserAgent =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/86.0.4240.183 Safari/537.36";
}

Backend::Backend(const QString &stateFile, QObject *parent)
    : QObject(parent),
      m_stateFile(stateFile.isEmpty()
                      ? QStandardPaths::writableLocation(QStandardPaths::StateLocation) + "/megasena/jogos.json"
                      : stateFile) {
    carregarJogos();
}

Backend::~Backend() = default;

QList<QStringList> Backend::jogosPadrao() {
    // The seven games that were hard-coded in the original megasena.py.
    return {{"01", "04", "09", "11", "22", "27"}, {"06", "13", "18", "19", "20", "21"},
            {"06", "15", "18", "24", "27", "37"}, {"25", "32", "34", "43", "51", "56"},
            {"12", "19", "24", "36", "37", "38"}, {"18", "20", "23", "25", "32", "51"},
            {"08", "12", "24", "36", "38", "58"}};
}

QString Backend::normalizeDezenas(const QString &texto) {
    const auto partes = texto.trimmed().split(QRegularExpression(QStringLiteral("[^0-9]+")), Qt::SkipEmptyParts);
    QStringList numeros;
    for (const auto &parte : partes) {
        bool ok = false;
        const int n = parte.toInt(&ok);
        if (!ok || n < 1 || n > 60)
            continue;
        numeros << QStringLiteral("%1").arg(n, 2, 10, QChar('0'));
    }
    return numeros.join(u' ');
}

QString Backend::validarDezenas(const QString &texto) {
    if (texto.contains(QRegularExpression(QStringLiteral("[A-Za-z]"))))
        return tr("Use only numbers and separators.");
    const auto partes = texto.trimmed().split(QRegularExpression(QStringLiteral("[^0-9]+")), Qt::SkipEmptyParts);
    if (partes.size() != 6)
        return tr("Enter exactly 6 numbers.");
    QSet<QString> vistos;
    for (const auto &parte : partes) {
        bool ok = false;
        const int n = parte.toInt(&ok);
        if (!ok || n < 1 || n > 60)
            return tr("Numbers must be between 01 and 60.");
        const QString chave = QStringLiteral("%1").arg(n, 2, 10, QChar('0'));
        if (vistos.contains(chave))
            return tr("Duplicate numbers are not allowed.");
        vistos.insert(chave);
    }
    return {};
}

void Backend::carregarJogos() {
    m_apostas = jogosPadrao();
    QFile arquivo(m_stateFile);
    if (!arquivo.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(arquivo.readAll());
    if (!doc.isArray())
        return;
    QList<QStringList> carregados;
    for (const auto &linhaValor : doc.array()) {
        const QJsonArray linha = linhaValor.toArray();
        if (linha.size() != 6)
            return;
        QStringList numeros;
        QSet<QString> unicos;
        for (const auto &valor : linha) {
            bool ok = false;
            const int n = valor.toString().toInt(&ok);
            if (!ok || n < 1 || n > 60)
                return;
            const QString chave = QStringLiteral("%1").arg(n, 2, 10, QChar('0'));
            if (unicos.contains(chave))
                return;
            unicos.insert(chave);
            numeros << chave;
        }
        carregados << numeros;
    }
    m_apostas = carregados;
}

void Backend::setStatus(const QString &status) {
    if (m_status == status)
        return;
    m_status = status;
    emit statusChanged(m_status);
}

void Backend::setLoading(bool loading) {
    if (m_loading == loading)
        return;
    m_loading = loading;
    emit loadingChanged();
}

void Backend::consultar() {
    if (m_loading)
        return;
    setLoading(true);
    setStatus(tr("Consulting the result at Caixa..."));

    QNetworkRequest pedido(QUrl(QString::fromLatin1(kUrl)));
    pedido.setRawHeader("User-Agent", QByteArray(kUserAgent));
    QNetworkReply *resposta = m_rede.get(pedido);

    // The original script used verify=False; keep that behavior for this host
    // so the app works with Caixa's certificate chain on Omarchy as well.
    connect(resposta, &QNetworkReply::sslErrors, this, [resposta](const QList<QSslError> &) {
        resposta->ignoreSslErrors();
    });

    connect(resposta, &QNetworkReply::finished, this, [this, resposta]() {
        resposta->deleteLater();
        setLoading(false);
        if (resposta->error() != QNetworkReply::NoError) {
            const QString mensagem = tr("Consultation failed: %1").arg(resposta->errorString());
            setStatus(mensagem);
            emit consultaFinalizada(false, mensagem);
            return;
        }
        QJsonParseError erro;
        const QJsonDocument doc = QJsonDocument::fromJson(resposta->readAll(), &erro);
        if (erro.error != QJsonParseError::NoError || !doc.isObject()) {
            const QString mensagem = tr("Invalid response from Caixa: %1").arg(erro.errorString());
            setStatus(mensagem);
            emit consultaFinalizada(false, mensagem);
            return;
        }
        aplicarResultado(doc.object());
        const QString mensagem = tr("Result for contest %1 updated.").arg(m_concurso);
        setStatus(mensagem);
        emit consultaFinalizada(true, mensagem);
    });
}

void Backend::aplicarResultado(const QJsonObject &dados) {
    m_tipoJogo = dados.value(QStringLiteral("tipoJogo")).toString();
    m_concurso = QString::number(dados.value(QStringLiteral("numero")).toInt());
    const QString dataBruta = dados.value(QStringLiteral("dataApuracao")).toString();
    const QDate data = QDate::fromString(dataBruta, QStringLiteral("dd/MM/yyyy"));
    m_dataApuracao = data.isValid() ? QLocale().toString(data, QLocale::ShortFormat) : dataBruta;

    m_dezenas.clear();
    for (const auto &valor : dados.value(QStringLiteral("listaDezenas")).toArray())
        m_dezenas << valor.toString();

    m_proximoPremio = QLocale().toCurrencyString(
        dados.value(QStringLiteral("valorEstimadoProximoConcurso")).toDouble(), QStringLiteral("R$"));

    m_rateios.clear();
    for (const auto &valor : dados.value(QStringLiteral("listaRateioPremio")).toArray()) {
        const QJsonObject faixa = valor.toObject();
        QVariantMap item;
        item.insert(QStringLiteral("faixa"), faixa.value(QStringLiteral("descricaoFaixa")).toString());
        item.insert(QStringLiteral("ganhadores"), faixa.value(QStringLiteral("numeroDeGanhadores")).toInt());
        item.insert(QStringLiteral("premio"),
                    QLocale().toCurrencyString(faixa.value(QStringLiteral("valorPremio")).toDouble(),
                                               QStringLiteral("R$")));
        m_rateios << item;
    }

    atualizarJogos();
    emit resultadoChanged();
}

void Backend::atualizarJogos() {
    m_jogos.clear();
    for (int i = 0; i < m_apostas.size(); ++i) {
        QSet<QString> acertadas;
        for (const auto &dezena : m_dezenas)
            if (m_apostas.at(i).contains(dezena))
                acertadas.insert(dezena);
        QStringList lista = acertadas.values();
        lista.sort();
        QVariantMap item;
        item.insert(QStringLiteral("numero"), i + 1);
        item.insert(QStringLiteral("dezenas"), m_apostas.at(i).join(u' '));
        item.insert(QStringLiteral("acertos"), lista.size());
        item.insert(QStringLiteral("acertadas"), lista.join(u' '));
        m_jogos << item;
    }
    emit jogosChanged();
}

void Backend::setJogo(int indice, const QString &dezenas) {
    if (indice < 0 || indice >= m_apostas.size())
        return;
    const auto partes = normalizeDezenas(dezenas).split(u' ', Qt::SkipEmptyParts);
    if (partes.size() != 6 || m_apostas.at(indice) == partes)
        return;
    m_apostas[indice] = partes;
    m_jogosAlterados = true;
    emit jogosAlteradosChanged();
    atualizarJogos();
}

QString Backend::dezenasDoJogo(int indice) const {
    if (indice < 0 || indice >= m_apostas.size())
        return {};
    return m_apostas.at(indice).join(u' ');
}

QString Backend::validarJogo(int indice) const {
    if (indice < 0 || indice >= m_apostas.size())
        return tr("Game does not exist.");
    return validarDezenas(dezenasDoJogo(indice));
}

void Backend::salvarJogos() {
    QJsonArray array;
    for (const auto &aposta : m_apostas) {
        QJsonArray linha;
        for (const auto &numero : aposta)
            linha.append(numero);
        array.append(linha);
    }
    QSaveFile arquivo(m_stateFile);
    const bool escrito = QDir().mkpath(QFileInfo(m_stateFile).absolutePath()) &&
                         arquivo.open(QIODevice::WriteOnly) &&
                         arquivo.write(QJsonDocument(array).toJson(QJsonDocument::Indented)) >= 0 &&
                         arquivo.commit();
    if (!escrito) {
        setStatus(tr("Could not save the games: %1").arg(arquivo.errorString()));
        return;
    }
    m_jogosAlterados = false;
    emit jogosAlteradosChanged();
    setStatus(tr("Games saved."));
}

void Backend::restaurarJogosPadrao() {
    m_apostas = jogosPadrao();
    m_jogosAlterados = true;
    emit jogosAlteradosChanged();
    atualizarJogos();
    setStatus(tr("Games restored. Save to confirm."));
}

int Backend::adicionarJogo() {
    m_apostas.append(QStringList());
    m_jogosAlterados = true;
    emit jogosAlteradosChanged();
    atualizarJogos();
    return m_apostas.size() - 1;
}

void Backend::removerJogo(int indice) {
    if (indice < 0 || indice >= m_apostas.size())
        return;
    m_apostas.removeAt(indice);
    m_jogosAlterados = true;
    emit jogosAlteradosChanged();
    atualizarJogos();
}

QJsonObject Backend::resultadoJson() const {
    QJsonObject objeto;
    objeto.insert(QStringLiteral("tipoJogo"), m_tipoJogo);
    objeto.insert(QStringLiteral("concurso"), m_concurso);
    objeto.insert(QStringLiteral("data"), m_dataApuracao);
    objeto.insert(QStringLiteral("dezenas"), QJsonArray::fromStringList(m_dezenas));
    objeto.insert(QStringLiteral("proximoPremio"), m_proximoPremio);
    QJsonArray rateios;
    for (const auto &rateio : m_rateios)
        rateios.append(QJsonValue::fromVariant(rateio));
    objeto.insert(QStringLiteral("rateios"), rateios);
    QJsonArray jogos;
    for (const auto &jogo : m_jogos)
        jogos.append(QJsonValue::fromVariant(jogo));
    objeto.insert(QStringLiteral("jogos"), jogos);
    return objeto;
}

QJsonObject Backend::estadoJson() const {
    QJsonArray jogos;
    for (int i = 0; i < m_apostas.size(); ++i) {
        QVariantMap item;
        item.insert(QStringLiteral("jogo"), i + 1);
        item.insert(QStringLiteral("dezenas"), m_apostas.at(i).join(u' '));
        jogos.append(QJsonValue::fromVariant(item));
    }
    QJsonObject objeto;
    objeto.insert(QStringLiteral("jogos"), jogos);
    return objeto;
}
