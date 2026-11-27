#pragma once

#include <QByteArray>
#include <QNetworkRequest>
#include <QString>
#include <QStringList>
#include <QUrl>

// The public Google Translate endpoint that googletrans uses under the hood.
// It needs no key, but it is unofficial: the app keeps a cache and a glossary
// in front of it so repeated reading costs nothing.
namespace GoogleTranslate {

struct Result {
    QString text;
    QString detected;
};

QUrl url(const QString &source, const QString &target);
QByteArray body(const QString &text);
QNetworkRequest request(const QUrl &url);
Result parse(const QByteArray &json);

}  // namespace GoogleTranslate

// Splits a text into pieces no longer than `limit` characters, preferring
// sentence and word boundaries. The endpoint stops around 5000 characters, so
// the default keeps a margin.
QStringList splitIntoBlocks(const QString &text, int limit = 4500);

// Splits a text on blank lines, keeping the paragraphs.
QStringList splitIntoParagraphs(const QString &text);
