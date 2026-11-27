#pragma once

#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QStringList>

class QNetworkReply;

// The app's one job: turn an amount in one currency into another one using
// rates fetched once from the public API. Every QML-visible value is a
// property, and every action is invokable from QML.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList currencyCodes READ currencyCodes NOTIFY currenciesChanged)
    Q_PROPERTY(QString from READ from NOTIFY fromChanged)
    Q_PROPERTY(QString to READ to NOTIFY toChanged)
    Q_PROPERTY(QString amount READ amount NOTIFY amountChanged)
    Q_PROPERTY(QString result READ result NOTIFY resultChanged)
    Q_PROPERTY(QString rate READ rate NOTIFY resultChanged)
    Q_PROPERTY(QString updated READ updated NOTIFY updatedChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString statusKind READ statusKind NOTIFY statusChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Backend(const QString &endpoint = {}, QObject *parent = nullptr);

    QStringList currencyCodes() const { return m_currencyCodes; }
    QString from() const { return m_from; }
    QString to() const { return m_to; }
    QString amount() const { return m_amount; }
    QString result() const { return m_result; }
    QString rate() const { return m_rate; }
    QString updated() const { return m_updated; }
    QString status() const { return m_status; }
    QString statusKind() const { return m_statusKind; }
    bool busy() const { return m_busy; }

    // Rates are relative to the API's base currency (USD), so a pair is a
    // division followed by a multiplication. Kept static for tests.
    static double convert(double value, double fromRate, double toRate);
    static bool parseRates(const QByteArray &data, QHash<QString, double> &rates,
                           qint64 &updatedEpoch, QString &error);
    static QHash<QString, QString> knownCurrencies();

    Q_INVOKABLE QString currencyName(const QString &code) const;
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setFrom(const QString &code);
    Q_INVOKABLE void setTo(const QString &code);
    Q_INVOKABLE void setAmount(const QString &value);
    Q_INVOKABLE void swap();
    Q_INVOKABLE void copyResult();

signals:
    void currenciesChanged();
    void fromChanged();
    void toChanged();
    void amountChanged();
    void resultChanged();
    void updatedChanged();
    void statusChanged();
    void busyChanged();

private slots:
    void onFinished(QNetworkReply *reply);

private:
    void recalculate();
    void fail(const QString &message);
    void setStatus(const QString &message, const QString &kind);
    void setBusy(bool busy);

    QString m_endpoint;
    QNetworkAccessManager m_manager;
    QNetworkReply *m_reply = nullptr;
    QHash<QString, double> m_rates;
    QStringList m_currencyCodes;
    QString m_from = "BRL";
    QString m_to = "USD";
    QString m_amount = "1";
    QString m_result = "—";
    QString m_rate = "—";
    QString m_updated;
    qint64 m_updatedEpoch = 0;
    QString m_status = tr("Ready to refresh rates.");
    QString m_statusKind = "idle";
    bool m_busy = false;
};
