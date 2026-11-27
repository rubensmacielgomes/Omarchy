// megasena — one job: consult the Mega-Sena result and check seven editable games.

#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QJsonDocument>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSaveFile>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <cstdio>

#include "backend.h"
#include "theme.h"
#include "translator.h"

namespace {
// Bundled in the binary so agents can learn the headless commands.
constexpr auto kSkill = R"SKILL(---
name: megasena
description: Consulta o resultado da Mega-Sena e confere os jogos salvos pelo app megasena.
---

# Mega-Sena

Use `megasena consultar --json` para obter o resultado atual, os rateios e a
conferência dos jogos salvos. Use `megasena jogos --json` para listar os jogos
salvos. Os comandos não abrem janela, imprimem JSON e saem com 0 (sucesso) ou 1
(erro, com a mensagem na saída padrão de erro).
)SKILL";
}

int main(int argc, char *argv[]) {
    // Headless commands must not connect to the compositor. The platform has
    // to be set before QGuiApplication is constructed.
    QStringList args;
    for (int i = 1; i < argc; ++i)
        args << QString::fromLocal8Bit(argv[i]);
    const QString comando = args.isEmpty() ? QStringLiteral("open") : args.first();
    const bool headless = comando != QStringLiteral("open");
    if (headless)
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("megasena"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setDesktopFileName(QStringLiteral("megasena"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("megasena")));

    QTextStream saida(stdout), erros(stderr);

    if (headless) {
        if (comando == QStringLiteral("consultar") || comando == QStringLiteral("conferir")) {
            Backend backend;
            QEventLoop loop;
            QTimer limite;
            limite.setSingleShot(true);
            bool concluido = false, sucesso = false;
            QString mensagem;
            QObject::connect(&limite, &QTimer::timeout, &loop, [&loop] { loop.quit(); });
            QObject::connect(&backend, &Backend::consultaFinalizada, &loop,
                             [&](bool ok, const QString &texto) {
                                 concluido = true;
                                 sucesso = ok;
                                 mensagem = texto;
                                 loop.quit();
                             });
            backend.consultar();
            limite.start(20000);
            loop.exec();
            if (!concluido) {
                erros << QStringLiteral("Tempo limite ao consultar a Caixa.\n");
                return 1;
            }
            if (!sucesso) {
                erros << mensagem << '\n';
                return 1;
            }
            saida << QJsonDocument(backend.resultadoJson()).toJson(QJsonDocument::Indented);
            return 0;
        }

        if (comando == QStringLiteral("jogos")) {
            Backend backend;
            saida << QJsonDocument(backend.estadoJson()).toJson(QJsonDocument::Indented);
            return 0;
        }

        if (comando == QStringLiteral("skill") && args.value(1) == QStringLiteral("install")) {
            const QString destino = QDir::homePath() + QStringLiteral("/.agents/skills/megasena/SKILL.md");
            if (!QDir().mkpath(QFileInfo(destino).absolutePath())) {
                erros << QStringLiteral("Não foi possível criar a pasta da skill.\n");
                return 1;
            }
            QSaveFile arquivo(destino);
            if (!arquivo.open(QIODevice::WriteOnly) || arquivo.write(QByteArray(kSkill)) < 0 || !arquivo.commit()) {
                erros << QStringLiteral("Não foi possível instalar a skill: ") << arquivo.errorString() << '\n';
                return 1;
            }
            saida << destino << '\n';
            return 0;
        }

        erros << QStringLiteral("Comando desconhecido: ") << comando
              << QStringLiteral("\nUse: megasena [open|consultar|jogos|skill install]\n");
        return 1;
    }

    QQuickStyle::setStyle(QStringLiteral("Material"));

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend;

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty(QStringLiteral("translator"), &translator);
    engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
