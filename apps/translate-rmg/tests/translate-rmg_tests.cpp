#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "database.h"
#include "glossary.h"
#include "googletranslate.h"
#include "theme.h"
#include "translator.h"

class TranslateRmgTests : public QObject {
    Q_OBJECT

private slots:
    void glossaryParsesTable()
    {
        const QString markdown = QStringLiteral(
            "# Glossário\n\n"
            "| Inglês | Português |\n"
            "| ------ | --------- |\n"
            "| torque | conjugado |\n"
            "| power factor | fator de potência |\n");
        const auto entries = Glossary::parse(markdown);
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.at(0).term, QString("torque"));
        QCOMPARE(entries.at(0).translation, QString("conjugado"));
        QCOMPARE(entries.at(1).term, QString("power factor"));
    }

    void glossaryWritesStarterFile()
    {
        QTemporaryDir dir;
        const QString path = dir.path() + "/glossário.md";
        QString error;
        QVERIFY(Glossary::ensureStarterFile(path, &error));
        QVERIFY(error.isEmpty());

        Glossary glossary(path);
        glossary.reload();
        QVERIFY(glossary.count() > 30);
    }

    void glossaryMasksLongestTermFirst()
    {
        QTemporaryDir dir;
        const QString path = dir.path() + "/glossário.md";
        write(path,
              "| Inglês | Português |\n"
              "| ------ | --------- |\n"
              "| power | potência |\n"
              "| power factor | fator de potência |\n");
        Glossary glossary(path);
        glossary.reload();

        const QString masked = glossary.mask("The power factor matters, not the power.");
        QVERIFY(!masked.contains("power factor"));
        QVERIFY(!masked.contains("power"));
        QCOMPARE(glossary.unmask(masked, false), QString("The power factor matters, not the power."));
        const QString portuguese = glossary.unmask(masked);
        QVERIFY(portuguese.contains("fator de potência"));
        QVERIFY(portuguese.contains("potência"));
        QCOMPARE(glossary.usedTerms(masked).size(), 2);
    }

    void glossaryIsCaseInsensitive()
    {
        QTemporaryDir dir;
        const QString path = dir.path() + "/glossário.md";
        write(path, "| Inglês | Português |\n| --- | --- |\n| torque | conjugado |\n");
        Glossary glossary(path);
        glossary.reload();
        QVERIFY(glossary.mask("Torque and TORQUE").contains("[[0]]"));
    }

    void splitIntoBlocksRespectsLimit()
    {
        const QString shortText = QStringLiteral("Uma frase curta.");
        QCOMPARE(splitIntoBlocks(shortText).size(), 1);

        const QString longText = QStringLiteral("This is a sentence about education and learning. ").repeated(300);
        const QStringList blocks = splitIntoBlocks(longText);
        QVERIFY(blocks.size() > 1);
        for (const QString &block : blocks)
            QVERIFY(block.size() <= 4500);
    }

    void splitIntoBlocksCutsGiantWords()
    {
        const QString giant = QStringLiteral("palavra ").repeated(2000);
        const QStringList blocks = splitIntoBlocks(giant);
        QVERIFY(blocks.size() >= 2);
        for (const QString &block : blocks)
            QVERIFY(block.size() <= 4500);
    }

    void splitIntoParagraphsKeepsBlankLines()
    {
        const QStringList parts = splitIntoParagraphs(QStringLiteral("Primeiro.\n\nSegundo."));
        QCOMPARE(parts.size(), 3);
        QCOMPARE(parts.at(0), QString("Primeiro."));
        QCOMPARE(parts.at(1), QString("\n\n"));
        QCOMPARE(parts.at(2), QString("Segundo."));
    }

    void googleParsesObjectResponse()
    {
        const auto result = GoogleTranslate::parse(
            R"({"sentences":[{"trans":"Olá "},{"trans":"mundo."}],"src":"en"})");
        QCOMPARE(result.text, QString("Olá mundo."));
        QCOMPARE(result.detected, QString("en"));
    }

    void googleParsesArrayResponse()
    {
        const auto result =
            GoogleTranslate::parse(R"([[["Olá","hello",null,null,10]],null,"en",null])");
        QCOMPARE(result.text, QString("Olá"));
        QCOMPARE(result.detected, QString("en"));
    }

    void googleBuildsUrlAndBody()
    {
        const QUrl address = GoogleTranslate::url(QStringLiteral("en"), QStringLiteral("pt"));
        QCOMPARE(address.host(), QString("translate.googleapis.com"));
        QVERIFY(address.query().contains("sl=en"));
        QVERIFY(address.query().contains("tl=pt"));
        QCOMPARE(GoogleTranslate::body(QStringLiteral("a b")), QByteArray("q=a%20b"));
    }

    void databaseSavesFindsAndLists()
    {
        QTemporaryDir dir;
        Database database(dir.path() + "/histórico.db");
        QString error;
        QVERIFY2(database.open(&error), qPrintable(error));

        database.save("en", "pt", "hello", "olá", "en");
        database.save("en", "pt", "hello", "olá de novo", "en");
        QCOMPARE(database.total(), 1);

        const auto found = database.find("en", "pt", "hello");
        QVERIFY(found.has_value());
        QCOMPARE(found->translated, QString("olá de novo"));

        const auto history = database.history("hel", false);
        QCOMPARE(history.size(), 1);
        QCOMPARE(history.first().detected, QString("en"));
        QVERIFY(!history.first().favorite);

        database.toggleFavorite(history.first().id);
        QCOMPARE(database.history("", true).size(), 1);
        QVERIFY(database.byId(history.first().id)->favorite);

        database.setFavorite(history.first().id, false);
        QCOMPARE(database.history("", true).size(), 0);
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFallsBackWithoutOmarchy()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json");
        const QString command = dir.filePath("hyprctl");
        auto writeFile = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
        };
        QVERIFY(writeFile(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(writeFile(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(writeFile(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorKeepsPortugueseAsSource()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/en.json", R"({"Traduzir": "Translate"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QVERIFY(translator.translate("Main", "Traduzir").isNull());
    }

    void translatorUsesEnglishCatalog()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "en\n");
        write(dir.path() + "/en.json",
              R"({"Traduzir": "Translate", "Traduzindo %n bloco(s)…": {"one": "Translating %n block…", "other": "Translating %n blocks…"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QCOMPARE(translator.translate("Main", "Traduzir"), QString("Translate"));

        // %n is substituted by QCoreApplication::translate, not by the raw
        // QTranslator call, so the plural cases go through the real entry.
        QCoreApplication::installTranslator(&translator);
        QCOMPARE(QCoreApplication::translate("Main", "Traduzindo %n bloco(s)…", nullptr, 1),
                 QString("Translating 1 block…"));
        QCOMPARE(QCoreApplication::translate("Main", "Traduzindo %n bloco(s)…", nullptr, 3),
                 QString("Translating 3 blocks…"));
        QCoreApplication::removeTranslator(&translator);
    }

    void translatorFallsBackToEnglishForOtherLanguages()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "de\n");
        write(dir.path() + "/en.json", R"({"Traduzir": "Translate"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("de"));
        QCOMPARE(translator.translate("Main", "Traduzir"), QString("Translate"));
    }

    // Online checks are opt-in so the normal test run never depends on the
    // Google endpoint. Run them with TRANSLATE_RMG_ONLINE=1.
    void backendTranslatesAsynchronously()
    {
        if (!qEnvironmentVariableIsSet("TRANSLATE_RMG_ONLINE"))
            QSKIP("defina TRANSLATE_RMG_ONLINE=1 para testar o serviço de tradução");

        QTemporaryDir dir;
        Backend backend(dir.path() + "/histórico.db", dir.path() + "/glossário.md");
        backend.setOrigem("en");
        backend.setDestino("pt");

        QSignalSpy spy(&backend, &Backend::traducaoChanged);
        backend.traduzir("The power factor of the induction motor is low.");
        QTRY_VERIFY_WITH_TIMEOUT(!backend.ocupado(), 40000);
        QVERIFY(!backend.traducao().isEmpty());
        QVERIFY2(backend.traducao().contains("fator de potência"),
                 qPrintable(backend.traducao()));
        QVERIFY(spy.count() >= 2);
        QCOMPARE(backend.detectado(), QString("en"));
    }

    void backendReadsSelectedPdfPage()
    {
        const QString path = qEnvironmentVariable("TRANSLATE_RMG_PDF");
        if (path.isEmpty())
            QSKIP("defina TRANSLATE_RMG_PDF=/caminho/arquivo.pdf para testar a extração");

        QTemporaryDir dir;
        Backend backend(dir.path() + "/histórico.db", dir.path() + "/glossário.md");
        QVERIFY(backend.abrirPdf(path));
        QVERIFY(backend.pdfTotal() > 0);
        QVERIFY(!backend.pdfTexto().isEmpty());
        QCOMPARE(backend.pdfPagina(), 0);
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(TranslateRmgTests)
#include "translate-rmg_tests.moc"
