#pragma once

#include <optional>

#include <QList>
#include <QSqlDatabase>
#include <QString>

// Cache of finished translations, which doubles as the study history: every
// row keeps the original, the translation, the detected language, when it was
// last used, and whether it is a favorite.
class Database {
public:
    struct Entry {
        int id = 0;
        QString source;
        QString translated;
        QString detected;
        qint64 used = 0;
        bool favorite = false;
    };

    explicit Database(const QString &path);
    ~Database();

    bool open(QString *error = nullptr);
    bool isOpen() const { return m_db.isOpen(); }

    void save(const QString &origin, const QString &destination, const QString &original,
              const QString &translated, const QString &detected);
    std::optional<Entry> find(const QString &origin, const QString &destination, const QString &original) const;
    std::optional<Entry> byId(int id) const;
    QList<Entry> history(const QString &filter, bool favoritesOnly, int limit = 200) const;
    void setFavorite(int id, bool favorite);
    void toggleFavorite(int id);
    int total() const;

private:
    QSqlDatabase m_db;
    QString m_path;
    QString m_connection;
};
