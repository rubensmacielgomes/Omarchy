// translate-rmg — traduz trechos de livros técnicos e exporta para o Obsidian.

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTextStream>
#include <QUrl>

#include <sys/stat.h>
#include <unistd.h>

#include "backend.h"
#include "theme.h"
#include "translator.h"

namespace {

// Piped or redirected input means the command-line mode; a terminal or an
// empty /dev/null (what a desktop launcher hands to the app) means the window.
bool stdinHasData() {
    struct stat info {};
    if (fstat(STDIN_FILENO, &info) != 0)
        return false;
    if (S_ISFIFO(info.st_mode))
        return true;
    if (S_ISREG(info.st_mode))
        return info.st_size > 0;
    return false;
}

QString readTextFile(const QString &path, QString *error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

}  // namespace

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("translate-rmg"));
    app.setApplicationDisplayName(QStringLiteral("Translate RMG"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    // Matches translate-rmg.desktop, so Wayland's app_id and the launcher
    // pick up the installed icon.
    app.setDesktopFileName(QStringLiteral("translate-rmg"));
    app.setWindowIcon(QIcon::fromTheme(QStringLiteral("translate-rmg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QObject::tr("Tradutor técnico para leitura de livros de engenharia."));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption selection(
        QStringLiteral("selecao"),
        QObject::tr("Abre a janela com o texto selecionado e traduz na hora."));
    QCommandLineOption text(QStringLiteral("texto"),
                            QObject::tr("Traduz o texto passado e imprime o resultado."),
                            QStringLiteral("texto"));
    QCommandLineOption file(QStringLiteral("arquivo"),
                            QObject::tr("Traduz o conteúdo de um arquivo de texto."),
                            QStringLiteral("caminho"));
    QCommandLineOption from(QStringLiteral("origem"),
                            QObject::tr("Código do idioma de origem (padrão: auto)."),
                            QStringLiteral("codigo"), QStringLiteral("auto"));
    QCommandLineOption to(QStringLiteral("destino"),
                          QObject::tr("Código do idioma de destino (padrão: pt)."),
                          QStringLiteral("codigo"), QStringLiteral("pt"));
    QCommandLineOption output(QStringLiteral("saida"),
                              QObject::tr("Grava a tradução neste arquivo em vez de imprimir."),
                              QStringLiteral("caminho"));
    parser.addOptions({selection, text, file, from, to, output});
    parser.process(app);

    const bool headless =
        parser.isSet(text) || parser.isSet(file) || parser.isSet(output)
        || (!parser.isSet(selection) && stdinHasData());

    if (headless) {
        QString source = parser.value(text);
        QString error;
        if (source.isEmpty() && parser.isSet(file))
            source = readTextFile(parser.value(file), &error);
        if (source.isEmpty() && !parser.isSet(file)) {
            QTextStream input(stdin);
            input.setEncoding(QStringConverter::Utf8);
            source = input.readAll();
        }
        if (!error.isEmpty()) {
            QTextStream(stderr) << QObject::tr("Erro ao ler o arquivo: %1").arg(error) << '\n';
            return 2;
        }
        if (source.trimmed().isEmpty()) {
            QTextStream(stderr) << QObject::tr("Nenhum texto para traduzir.") << '\n';
            return 2;
        }

        Backend backend;
        QString translated;
        QString detected;
        if (!backend.traduzirAgora(source, parser.value(from), parser.value(to), &translated,
                                   &detected, &error)) {
            QTextStream(stderr) << QObject::tr("Erro: %1").arg(error) << '\n';
            return 1;
        }

        if (parser.isSet(output)) {
            QFile destination(parser.value(output));
            if (!destination.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
                QTextStream(stderr) << QObject::tr("Erro ao gravar a tradução: %1")
                                           .arg(destination.errorString())
                                    << '\n';
                return 2;
            }
            destination.write(translated.toUtf8());
            destination.write("\n");
        } else {
            QTextStream(stdout) << translated << '\n';
        }
        return 0;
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

    if (parser.isSet(selection))
        QMetaObject::invokeMethod(&backend, "prepararSelecao", Qt::QueuedConnection);

    return app.exec();
}
