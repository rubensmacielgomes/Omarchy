#include "database.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

Database::Entry entryFrom(const QSqlQuery &query) {
    Database::Entry entry;
    entry.id = query.value(0).toInt();
    entry.source = query.value(1).toString();
    entry.translated = query.value(2).toString();
    entry.detected = query.value(3).toString();
    entry.used = query.value(4).toLongLong();
    entry.favorite = query.value(5).toBool();
    return entry;
}

}  // namespace

Database::Database(const QString &path)
    : m_path(path),
      m_connection(QStringLiteral("translate-rmg-%1").arg(reinterpret_cast<quintptr>(this), 0, 16)) {}

Database::~Database() {
    if (m_db.isOpen())
        m_db.close();
    m_db = QSqlDatabase();
    QSqlDatabase::removeDatabase(m_connection);
}

bool Database::open(QString *error) {
    if (m_db.isOpen())
        return true;

    const QDir directory = QFileInfo(m_path).absoluteDir();
    if (!directory.exists() && !QDir().mkpath(directory.absolutePath())) {
        if (error)
            *error = QStringLiteral("não foi possível criar %1").arg(directory.absolutePath());
        return false;
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
    m_db.setDatabaseName(m_path);
    if (!m_db.open()) {
        if (error)
            *error = m_db.lastError().text();
        return false;
    }

    QSqlQuery query(m_db);
    query.exec(QStringLiteral("PRAGMA journal_mode=WAL"));
    if (!query.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS translations ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "origin TEXT NOT NULL,"
            "destination TEXT NOT NULL,"
            "source TEXT NOT NULL,"
            "translated TEXT NOT NULL,"
            "detected TEXT NOT NULL DEFAULT '',"
            "used INTEGER NOT NULL DEFAULT 0,"
            "favorite INTEGER NOT NULL DEFAULT 0,"
            "UNIQUE(origin, destination, source))"))) {
        if (error)
            *error = query.lastError().text();
        return false;
    }
    return true;
}

void Database::save(const QString &origin, const QString &destination, const QString &original,
                    const QString &translated, const QString &detected) {
    if (!m_db.isOpen())
        return;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO translations (origin, destination, source, translated, detected, used, favorite) "
        "VALUES (?, ?, ?, ?, ?, ?, 0) "
        "ON CONFLICT(origin, destination, source) DO UPDATE SET "
        "translated = excluded.translated, detected = excluded.detected, used = excluded.used"));
    query.addBindValue(origin);
    query.addBindValue(destination);
    query.addBindValue(original);
    query.addBindValue(translated);
    query.addBindValue(detected);
    query.addBindValue(QDateTime::currentSecsSinceEpoch());
    query.exec();
}

std::optional<Database::Entry> Database::find(const QString &origin, const QString &destination,
                                             const QString &original) const {
    if (!m_db.isOpen())
        return std::nullopt;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT id, source, translated, detected, used, favorite FROM translations "
        "WHERE origin = ? AND destination = ? AND source = ?"));
    query.addBindValue(origin);
    query.addBindValue(destination);
    query.addBindValue(original);
    if (!query.exec() || !query.next())
        return std::nullopt;
    return entryFrom(query);
}

std::optional<Database::Entry> Database::byId(int id) const {
    if (!m_db.isOpen())
        return std::nullopt;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT id, source, translated, detected, used, favorite FROM translations WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec() || !query.next())
        return std::nullopt;
    return entryFrom(query);
}

QList<Database::Entry> Database::history(const QString &filter, bool favoritesOnly, int limit) const {
    QList<Entry> entries;
    if (!m_db.isOpen())
        return entries;

    QString statement = QStringLiteral(
        "SELECT id, source, translated, detected, used, favorite FROM translations WHERE 1 = 1");
    if (favoritesOnly)
        statement += QStringLiteral(" AND favorite = 1");
    if (!filter.trimmed().isEmpty())
        statement += QStringLiteral(" AND (source LIKE ? OR translated LIKE ?)");
    statement += QStringLiteral(" ORDER BY favorite DESC, used DESC LIMIT ?");

    QSqlQuery query(m_db);
    query.prepare(statement);
    if (!filter.trimmed().isEmpty()) {
        const QString pattern = QLatin1Char('%') + filter.trimmed() + QLatin1Char('%');
        query.addBindValue(pattern);
        query.addBindValue(pattern);
    }
    query.addBindValue(limit);
    if (!query.exec())
        return entries;
    while (query.next())
        entries.append(entryFrom(query));
    return entries;
}

void Database::setFavorite(int id, bool favorite) {
    if (!m_db.isOpen())
        return;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("UPDATE translations SET favorite = ? WHERE id = ?"));
    query.addBindValue(favorite ? 1 : 0);
    query.addBindValue(id);
    query.exec();
}

void Database::toggleFavorite(int id) {
    if (!m_db.isOpen())
        return;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("UPDATE translations SET favorite = 1 - favorite WHERE id = ?"));
    query.addBindValue(id);
    query.exec();
}

int Database::total() const {
    if (!m_db.isOpen())
        return 0;
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM translations")) || !query.next())
        return 0;
    return query.value(0).toInt();
}
