#include "backend.h"

#include <QClipboard>
#include <QDateTime>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLocale>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

#include <utility>

Backend::Backend(const QString &endpoint, QObject *parent)
    : QObject(parent),
      m_endpoint(endpoint.isEmpty() ? QStringLiteral("https://open.er-api.com/v6/latest/USD") : endpoint) {
    // All pairs are computed from one request, so a single fetch covers every
    // currency the API publishes.
    connect(&m_manager, &QNetworkAccessManager::finished, this, &Backend::onFinished);
}

double Backend::convert(double value, double fromRate, double toRate) {
    if (fromRate <= 0 || toRate <= 0)
        return 0;
    return value / fromRate * toRate;
}

bool Backend::parseRates(const QByteArray &data, QHash<QString, double> &rates,
                         qint64 &updatedEpoch, QString &error) {
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = QObject::tr("Invalid response from the API.");
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value("result").toString() != "success") {
        const QString reason = root.value("error-type").toString(QObject::tr("unknown reason"));
        error = QObject::tr("The API rejected the request: %1").arg(reason);
        return false;
    }

    const QJsonObject object = root.value("rates").toObject();
    if (object.isEmpty()) {
        error = QObject::tr("Could not get exchange rates.");
        return false;
    }

    QHash<QString, double> parsed;
    for (auto it = object.begin(); it != object.end(); ++it) {
        const double value = it.value().toDouble(-1);
        if (value > 0)
            parsed.insert(it.key(), value);
    }
    const QString base = root.value("base_code").toString(QStringLiteral("USD"));
    if (!parsed.contains(base))
        parsed.insert(base, 1.0);
    if (parsed.size() < 2) {
        error = QObject::tr("Could not get exchange rates.");
        return false;
    }

    rates = parsed;
    updatedEpoch = static_cast<qint64>(root.value("time_last_update_unix").toDouble());
    error.clear();
    return true;
}

QHash<QString, QString> Backend::knownCurrencies() {
    // Qt 6 no longer exposes QLocale::Currency, so names for the common codes
    // live here; any other code from the API still appears as its ISO symbol.
    return {
        {"AED", "UAE dirham"},       {"ARS", "Argentine peso"},   {"AUD", "Australian dollar"},
        {"BDT", "Bangladeshi taka"}, {"BGN", "Bulgarian lev"},     {"BRL", "Brazilian real"},
        {"CAD", "Canadian dollar"},  {"CHF", "Swiss franc"},      {"CLP", "Chilean peso"},
        {"CNY", "Chinese yuan"},     {"COP", "Colombian peso"},   {"CZK", "Czech koruna"},
        {"DKK", "Danish krone"},     {"EGP", "Egyptian pound"},   {"EUR", "Euro"},
        {"GBP", "British pound"},    {"HKD", "Hong Kong dollar"}, {"HUF", "Hungarian forint"},
        {"IDR", "Indonesian rupiah"},{"ILS", "Israeli shekel"},   {"INR", "Indian rupee"},
        {"ISK", "Icelandic króna"},  {"JPY", "Japanese yen"},     {"KES", "Kenyan shilling"},
        {"KRW", "South Korean won"}, {"MXN", "Mexican peso"},     {"MYR", "Malaysian ringgit"},
        {"NGN", "Nigerian naira"},   {"NOK", "Norwegian krone"},  {"NZD", "New Zealand dollar"},
        {"PHP", "Philippine peso"},  {"PLN", "Polish zloty"},     {"RON", "Romanian leu"},
        {"RUB", "Russian ruble"},    {"SAR", "Saudi riyal"},      {"SEK", "Swedish krona"},
        {"SGD", "Singapore dollar"}, {"THB", "Thai baht"},        {"TRY", "Turkish lira"},
        {"TWD", "Taiwan dollar"},    {"UAH", "Ukrainian hryvnia"},{"USD", "US dollar"},
        {"VND", "Vietnamese dong"},  {"ZAR", "South African rand"},
    };
}

QString Backend::currencyName(const QString &code) const {
    return knownCurrencies().value(code);
}

void Backend::refresh() {
    // Ignore a second request while one is in flight instead of stacking
    // replies that would overwrite each other.
    if (m_reply)
        return;
    setBusy(true);
    setStatus(tr("Refreshing rates..."), "loading");
    m_reply = m_manager.get(QNetworkRequest(QUrl(m_endpoint)));
}

void Backend::onFinished(QNetworkReply *reply) {
    if (reply != m_reply) {
        reply->deleteLater();
        return;
    }
    m_reply = nullptr;
    reply->deleteLater();
    setBusy(false);

    if (reply->error() != QNetworkReply::NoError) {
        fail(tr("Connection failed: %1").arg(reply->errorString()));
        return;
    }

    QHash<QString, double> rates;
    qint64 updatedEpoch = 0;
    QString error;
    if (!parseRates(reply->readAll(), rates, updatedEpoch, error)) {
        fail(error);
        return;
    }

    m_rates = rates;
    m_updatedEpoch = updatedEpoch;
    m_currencyCodes = rates.keys();
    m_currencyCodes.sort();

    // Keep both selectors valid when the API changes its list.
    if (!m_currencyCodes.contains(m_from))
        m_from = m_currencyCodes.value(0);
    if (!m_currencyCodes.contains(m_to) || m_to == m_from)
        m_to = m_currencyCodes.value(m_currencyCodes.indexOf(m_from) == 0 ? 1 : 0);

    if (m_updatedEpoch > 0) {
        const QDateTime when = QDateTime::fromSecsSinceEpoch(m_updatedEpoch).toLocalTime();
        m_updated = QLocale().toString(when, QLocale::ShortFormat);
    }

    emit currenciesChanged();
    emit fromChanged();
    emit toChanged();
    emit updatedChanged();
    setStatus(tr("Rates updated."), "ok");
    recalculate();
}

void Backend::setFrom(const QString &code) {
    if (code.isEmpty() || !m_currencyCodes.contains(code) || code == m_from)
        return;
    if (code == m_to) {
        const QString previous = m_from;
        m_from = code;
        m_to = previous;
        emit toChanged();
    } else {
        m_from = code;
    }
    emit fromChanged();
    recalculate();
}

void Backend::setTo(const QString &code) {
    if (code.isEmpty() || !m_currencyCodes.contains(code) || code == m_to)
        return;
    if (code == m_from) {
        const QString previous = m_to;
        m_to = code;
        m_from = previous;
        emit fromChanged();
    } else {
        m_to = code;
    }
    emit toChanged();
    recalculate();
}

void Backend::setAmount(const QString &value) {
    if (m_amount == value)
        return;
    m_amount = value;
    emit amountChanged();
    recalculate();
}

void Backend::swap() {
    if (m_from.isEmpty() || m_to.isEmpty())
        return;
    std::swap(m_from, m_to);
    emit fromChanged();
    emit toChanged();
    recalculate();
}

void Backend::copyResult() {
    if (m_result.isEmpty() || m_result == "—")
        return;
    QGuiApplication::clipboard()->setText(m_result);
    setStatus(tr("Result copied."), "ok");
}

void Backend::recalculate() {
    bool ok = false;
    const double value = QLocale().toDouble(m_amount, &ok);
    if (!ok || !m_rates.contains(m_from) || !m_rates.contains(m_to)) {
        m_result = "—";
        m_rate = "—";
        emit resultChanged();
        return;
    }

    const double fromRate = m_rates.value(m_from);
    const double toRate = m_rates.value(m_to);
    m_result = QLocale().toString(convert(value, fromRate, toRate), 'f', 2) + " " + m_to;
    m_rate = QLocale().toString(convert(1.0, fromRate, toRate), 'f', 4) + " " + m_to + " / 1 " + m_from;
    emit resultChanged();
}

void Backend::fail(const QString &message) {
    m_result = "—";
    m_rate = "—";
    emit resultChanged();
    setStatus(message, "error");
}

void Backend::setStatus(const QString &message, const QString &kind) {
    if (m_status == message && m_statusKind == kind)
        return;
    m_status = message;
    m_statusKind = kind;
    emit statusChanged();
}

void Backend::setBusy(bool busy) {
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
