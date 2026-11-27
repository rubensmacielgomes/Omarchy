#pragma once

#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

// Technical glossary kept as a Markdown table in the Obsidian vault. The terms
// are swapped for placeholders before the text is sent, so the translator
// cannot paraphrase them, and put back with the chosen translation afterwards.
class Glossary {
public:
    struct Entry {
        QString term;
        QString translation;
    };

    Glossary(const QString &path = {});

    static QString defaultPath();
    static QList<Entry> parse(const QString &markdown);
    static bool ensureStarterFile(const QString &path, QString *error = nullptr);

    QString path() const { return m_path; }
    int count() const { return m_entries.size(); }
    QList<Entry> entries() const { return m_entries; }

    void reload();

    QString mask(const QString &text) const;
    QString unmask(const QString &translated, bool useTranslation = true) const;
    QStringList usedTerms(const QString &masked) const;

private:
    QString m_path;
    QList<Entry> m_entries;
};
