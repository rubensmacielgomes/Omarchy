#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "theme.h"
#include "translator.h"

class CambioTests : public QObject {
    Q_OBJECT

private slots:
    void parsesRatesFromTheApi()
    {
        const QByteArray json = R"({"result":"success","base_code":"USD","time_last_update_unix":1795305752,
            "rates":{"USD":1,"BRL":5.3,"EUR":0.9,"IGNORED":-1}})";
        QHash<QString, double> rates;
        qint64 updated = 0;
        QString error;

        QVERIFY(Backend::parseRates(json, rates, updated, error));
        QVERIFY(error.isEmpty());
        QCOMPARE(rates.size(), 3);
        QCOMPARE(rates.value("BRL"), 5.3);
        QCOMPARE(rates.value("EUR"), 0.9);
        QCOMPARE(updated, Q_INT64_C(1795305752));
    }

    void rejectsBadResponses()
    {
        QHash<QString, double> rates;
        qint64 updated = 0;
        QString error;

        QVERIFY(!Backend::parseRates("not json", rates, updated, error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!Backend::parseRates(R"({"result":"error","error-type":"unsupported-code"})",
                                     rates, updated, error));
        QVERIFY(error.contains("unsupported-code"));
    }

    void convertsAcrossCurrencies()
    {
        // Rates are relative to USD: BRL -> EUR is amount / BRL * EUR.
        QVERIFY(qFuzzyCompare(Backend::convert(100, 5.3, 0.9), 100.0 / 5.3 * 0.9));
        QCOMPARE(Backend::convert(10, 0, 1), 0.0);
        QCOMPARE(Backend::convert(10, 1, -1), 0.0);
    }

    void namesCommonCurrencies()
    {
        Backend backend;
        QCOMPARE(backend.currencyName("USD"), QString("US dollar"));
        QVERIFY(backend.currencyName("ZZZ").isEmpty());
    }

    void invalidAmountClearsTheResult()
    {
        Backend backend;
        QCOMPARE(backend.result(), QString("—"));
        backend.setAmount("abc");
        QCOMPARE(backend.result(), QString("—"));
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
        QFile colors(dir.path() + "/theme/colors.toml");
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#112233\"\n");
        colors.close();

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Swap": "Trocar", "Amount": "Valor"})");
        write(dir.path() + "/pt-BR.json", R"({"Swap": "Inverter"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Swap"), QString("Inverter"));
        QCOMPARE(translator.translate("Main", "Amount"), QString("Valor"));
        QVERIFY(translator.translate("Main", "Rate").isNull());
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(CambioTests)
#include "cambio_tests.moc"
