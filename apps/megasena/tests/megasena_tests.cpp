#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"

class MegasenaTests : public QObject {
    Q_OBJECT

private slots:
    void jogosPadrao()
    {
        const auto jogos = Backend::jogosPadrao();
        QCOMPARE(jogos.size(), 7);
        QCOMPARE(jogos.first(), QStringList({"01", "04", "09", "11", "22", "27"}));
    }

    void normalizaEValida()
    {
        QCOMPARE(Backend::normalizeDezenas("1, 4 9-11;22 27"), QString("01 04 09 11 22 27"));
        QVERIFY(Backend::validarDezenas("01 04 09 11 22 27").isEmpty());
        QVERIFY(!Backend::validarDezenas("01 02 03").isEmpty());
        QVERIFY(!Backend::validarDezenas("01 02 03 04 05 61").isEmpty());
        QVERIFY(!Backend::validarDezenas("01 01 02 03 04 05").isEmpty());
        QVERIFY(!Backend::validarDezenas("abc 02 03 04 05 06").isEmpty());
    }

    void salvaECarrega()
    {
        QTemporaryDir dir;
        const QString arquivo = dir.filePath("jogos.json");
        Backend backend(arquivo);
        backend.setJogo(0, "02 03 04 05 06 07");
        QVERIFY(backend.jogosAlterados());
        backend.salvarJogos();
        QVERIFY(!backend.jogosAlterados());
        QVERIFY(QFile::exists(arquivo));

        Backend reaberta(arquivo);
        QCOMPARE(reaberta.dezenasDoJogo(0), QString("02 03 04 05 06 07"));
    }

    void restauraPadrao()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("jogos.json"));
        backend.setJogo(2, "02 03 04 05 06 07");
        backend.restaurarJogosPadrao();
        QCOMPARE(backend.dezenasDoJogo(2), Backend::jogosPadrao().at(2).join(' '));
        QVERIFY(backend.jogosAlterados());
    }

    void adicionaERemoveJogo()
    {
        QTemporaryDir dir;
        const QString arquivo = dir.filePath("jogos.json");
        Backend backend(arquivo);
        QCOMPARE(backend.quantidadeJogos(), 7);
        const int indice = backend.adicionarJogo();
        QCOMPARE(indice, 7);
        QCOMPARE(backend.quantidadeJogos(), 8);
        backend.setJogo(indice, "01 02 03 04 05 06");
        backend.salvarJogos();

        Backend reaberta(arquivo);
        QCOMPARE(reaberta.quantidadeJogos(), 8);
        QCOMPARE(reaberta.dezenasDoJogo(7), QString("01 02 03 04 05 06"));
        reaberta.removerJogo(7);
        QCOMPARE(reaberta.quantidadeJogos(), 7);
        reaberta.removerJogo(0);
        QCOMPARE(reaberta.quantidadeJogos(), 6);
    }

    void salvaListaVazia()
    {
        QTemporaryDir dir;
        const QString arquivo = dir.filePath("jogos.json");
        Backend backend(arquivo);
        while (backend.quantidadeJogos() > 0)
            backend.removerJogo(0);
        backend.salvarJogos();

        Backend reaberta(arquivo);
        QCOMPARE(reaberta.quantidadeJogos(), 0);
        QVERIFY(reaberta.estadoJson().value("jogos").toArray().isEmpty());
    }

    void confereAcertos()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("jogos.json"));
        QJsonObject resultado;
        resultado.insert("tipoJogo", "Mega-Sena");
        resultado.insert("numero", 1234);
        resultado.insert("dataApuracao", "19/11/2026");
        resultado.insert("listaDezenas", QJsonArray::fromStringList({"01", "04", "09", "11", "22", "99"}));
        resultado.insert("valorEstimadoProximoConcurso", 1000000.5);
        backend.aplicarResultado(resultado);

        QCOMPARE(backend.concurso(), QString("1234"));
        QCOMPARE(backend.dezenas().size(), 6);
        const auto jogo = backend.jogos().first().toMap();
        QCOMPARE(jogo.value("acertos").toInt(), 5);
        QCOMPARE(jogo.value("acertadas").toString(), QString("01 04 09 11 22"));
        QCOMPARE(backend.jogos().at(1).toMap().value("acertos").toInt(), 0);
    }

    void resultadoJson()
    {
        QTemporaryDir dir;
        Backend backend(dir.filePath("jogos.json"));
        QJsonObject resultado;
        resultado.insert("numero", 1);
        resultado.insert("listaDezenas", QJsonArray::fromStringList({"01", "02", "03", "04", "05", "06"}));
        backend.aplicarResultado(resultado);

        const QJsonObject doc = backend.resultadoJson();
        QCOMPARE(doc.value("concurso").toString(), QString("1"));
        QCOMPARE(doc.value("jogos").toArray().size(), 7);
        QCOMPARE(backend.estadoJson().value("jogos").toArray().size(), 7);
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        QVERIFY(write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(write(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(write(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "ru\n"));
        QVERIFY(write(dir.path() + "/en.json", R"({"%n hit": {"one": "%n hit", "other": "%n hits"}})"));
        QVERIFY(write(dir.path() + "/ru.json", R"({"%n hit": {"one": "%n удар", "few": "%n удара", "many": "%n ударов", "other": "%n удара"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n hit", nullptr, 21), QString("%n удар"));
        QCOMPARE(translator.translate("Main", "%n hit", nullptr, 22), QString("%n удара"));
        QCOMPARE(translator.translate("Main", "%n hit", nullptr, 25), QString("%n ударов"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

private:
    static bool write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
    }
};

QTEST_MAIN(MegasenaTests)
#include "megasena_tests.moc"
