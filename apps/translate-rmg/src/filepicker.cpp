// Portal file picking follows Omacut (MIT, David Heinemeier Hansson).
#include "filepicker.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDateTime>
#include <QList>
#include <QUrl>

namespace {
constexpr auto kService = "org.freedesktop.portal.Desktop";
constexpr auto kPath = "/org/freedesktop/portal/desktop";
constexpr auto kInterface = "org.freedesktop.portal.FileChooser";
constexpr auto kRequestInterface = "org.freedesktop.portal.Request";

// O portal espera "a(sa(us))": nome do filtro e pares (tipo, padrão), com
// tipo 0 = glob. Qt só monta essa assinatura com tipos nomeados.
struct PortalFilterPattern {
    uint type;
    QString pattern;
};

struct PortalFilter {
    QString name;
    QList<PortalFilterPattern> patterns;
};

QDBusArgument &operator<<(QDBusArgument &argument, const PortalFilterPattern &pattern) {
    argument.beginStructure();
    argument << pattern.type << pattern.pattern;
    argument.endStructure();
    return argument;
}

QDBusArgument &operator<<(QDBusArgument &argument, const PortalFilter &filter) {
    argument.beginStructure();
    argument << filter.name << filter.patterns;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, PortalFilterPattern &pattern) {
    argument.beginStructure();
    argument >> pattern.type >> pattern.pattern;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, PortalFilter &filter) {
    argument.beginStructure();
    argument >> filter.name >> filter.patterns;
    argument.endStructure();
    return argument;
}

}  // namespace

Q_DECLARE_METATYPE(PortalFilterPattern)
Q_DECLARE_METATYPE(PortalFilter)

FilePicker::FilePicker(QObject *parent) : QObject(parent) {
    // Sem o registro, o QtDBus não sabe assinar os tipos do filtro e aborta ao
    // montar a chamada.
    static const bool registered = [] {
        qDBusRegisterMetaType<PortalFilterPattern>();
        qDBusRegisterMetaType<PortalFilter>();
        qDBusRegisterMetaType<QList<PortalFilter>>();
        return true;
    }();
    Q_UNUSED(registered);
}

void FilePicker::pickPdf() {
    if (m_waiting) {
        emit failed(tr("A janela de escolha de arquivo já está aberta."));
        return;
    }
    m_waiting = true;
    // handle_token vira parte de um caminho D-Bus: só vale [A-Za-z0-9_], então
    // nada de hífen no nome do app aqui.
    m_token = QStringLiteral("translatermg%1").arg(QDateTime::currentMSecsSinceEpoch());

    QVariantMap options;
    options.insert(QStringLiteral("handle_token"), m_token);
    options.insert(QStringLiteral("multiple"), false);

    // O portal espera a(sa(us)): nome do filtro e pares (tipo, padrão), com
    // tipo 0 = glob. Um QVariantList de mapas vira "av" e é recusado.
    QList<PortalFilter> filters;
    filters.append(PortalFilter{tr("Documentos PDF"), {{0, QStringLiteral("*.pdf")}}});
    options.insert(QStringLiteral("filters"), QVariant::fromValue(filters));

    QDBusMessage message = QDBusMessage::createMethodCall(
        QLatin1String(kService), QLatin1String(kPath), QLatin1String(kInterface),
        QStringLiteral("OpenFile"));
    message << QString() << tr("Escolher um PDF") << options;

    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QDBusObjectPath> reply = *call;
        if (reply.isError()) {
            m_waiting = false;
            emit failed(tr("O seletor de arquivos do sistema não respondeu: %1").arg(reply.error().message()));
            return;
        }

        const QString request = reply.value().path();
        const bool connected = QDBusConnection::sessionBus().connect(
            QLatin1String(kService), request, QLatin1String(kRequestInterface),
            QStringLiteral("Response"), this, SLOT(handleResponse(uint, QVariantMap)));
        if (!connected) {
            m_waiting = false;
            emit failed(tr("Não foi possível acompanhar o seletor de arquivos do sistema."));
        }
    });
}

void FilePicker::handleResponse(uint response, const QVariantMap &results) {
    m_waiting = false;
    if (response != 0) {
        emit failed(tr("Seleção de PDF cancelada."));
        return;
    }
    const QStringList uris = results.value(QStringLiteral("uris")).toStringList();
    if (uris.isEmpty()) {
        emit failed(tr("Nenhum arquivo foi escolhido."));
        return;
    }
    const QString path = QUrl(uris.first()).toLocalFile();
    if (path.isEmpty()) {
        emit failed(tr("O seletor devolveu um endereço que não é um arquivo local."));
        return;
    }
    emit picked(path);
}
