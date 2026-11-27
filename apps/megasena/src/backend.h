#pragma once

#include <QJsonObject>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString concurso READ concurso NOTIFY resultadoChanged)
    Q_PROPERTY(QString dataApuracao READ dataApuracao NOTIFY resultadoChanged)
    Q_PROPERTY(QString tipoJogo READ tipoJogo NOTIFY resultadoChanged)
    Q_PROPERTY(QStringList dezenas READ dezenas NOTIFY resultadoChanged)
    Q_PROPERTY(int quantidadeJogos READ quantidadeJogos NOTIFY jogosChanged)
    Q_PROPERTY(QVariantList jogos READ jogos NOTIFY jogosChanged)
    Q_PROPERTY(QVariantList rateios READ rateios NOTIFY resultadoChanged)
    Q_PROPERTY(QString proximoPremio READ proximoPremio NOTIFY resultadoChanged)
    Q_PROPERTY(bool jogosAlterados READ jogosAlterados NOTIFY jogosAlteradosChanged)

public:
    explicit Backend(const QString &stateFile = QString(), QObject *parent = nullptr);
    ~Backend() override;

    bool loading() const { return m_loading; }
    QString status() const { return m_status; }
    QString concurso() const { return m_concurso; }
    QString dataApuracao() const { return m_dataApuracao; }
    QString tipoJogo() const { return m_tipoJogo; }
    QStringList dezenas() const { return m_dezenas; }
    int quantidadeJogos() const { return m_apostas.size(); }
    QVariantList jogos() const { return m_jogos; }
    QVariantList rateios() const { return m_rateios; }
    QString proximoPremio() const { return m_proximoPremio; }
    bool jogosAlterados() const { return m_jogosAlterados; }

    static QList<QStringList> jogosPadrao();
    static QString normalizeDezenas(const QString &texto);
    static QString validarDezenas(const QString &texto);

    Q_INVOKABLE void consultar();
    Q_INVOKABLE void setJogo(int indice, const QString &dezenas);
    Q_INVOKABLE QString dezenasDoJogo(int indice) const;
    Q_INVOKABLE QString validarJogo(int indice) const;
    Q_INVOKABLE void salvarJogos();
    Q_INVOKABLE void restaurarJogosPadrao();
    Q_INVOKABLE int adicionarJogo();
    Q_INVOKABLE void removerJogo(int indice);

    // Public so the headless CLI and the tests can use them without a window.
    void aplicarResultado(const QJsonObject &dados);
    QJsonObject resultadoJson() const;
    QJsonObject estadoJson() const;

signals:
    void loadingChanged();
    void statusChanged(const QString &status);
    void resultadoChanged();
    void jogosChanged();
    void jogosAlteradosChanged();
    void consultaFinalizada(bool sucesso, const QString &mensagem);

private:
    void carregarJogos();
    void atualizarJogos();
    void setStatus(const QString &status);
    void setLoading(bool loading);

    QNetworkAccessManager m_rede;
    QString m_stateFile;
    QString m_status;
    QString m_concurso;
    QString m_dataApuracao;
    QString m_tipoJogo;
    QStringList m_dezenas;
    QVariantList m_jogos;
    QVariantList m_rateios;
    QString m_proximoPremio;
    QList<QStringList> m_apostas;
    bool m_loading = false;
    bool m_jogosAlterados = false;
};
