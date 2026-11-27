#include "googletranslate.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QUrlQuery>

namespace {

QStringList splitWords(const QString &text, int limit) {
    QStringList parts;
    QString current;
    const QStringList words = text.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    for (const QString &word : words) {
        const QString candidate = current.isEmpty() ? word : current + ' ' + word;
        if (candidate.size() > limit && !current.isEmpty()) {
            parts.append(current);
            current = word;
        } else {
            current = candidate;
        }
    }
    if (!current.isEmpty())
        parts.append(current);
    return parts;
}

}  // namespace

namespace GoogleTranslate {

QUrl url(const QString &source, const QString &target) {
    QUrl result(QStringLiteral("https://translate.googleapis.com/translate_a/single"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client"), QStringLiteral("gtx"));
    query.addQueryItem(QStringLiteral("sl"), source);
    query.addQueryItem(QStringLiteral("tl"), target);
    query.addQueryItem(QStringLiteral("dt"), QStringLiteral("t"));
    query.addQueryItem(QStringLiteral("dj"), QStringLiteral("1"));
    result.setQuery(query);
    return result;
}

QByteArray body(const QString &text) {
    return "q=" + QUrl::toPercentEncoding(text);
}

QNetworkRequest request(const QUrl &address) {
    QNetworkRequest result(address);
    result.setHeader(QNetworkRequest::ContentTypeHeader,
                     QStringLiteral("application/x-www-form-urlencoded; charset=UTF-8"));
    result.setHeader(QNetworkRequest::UserAgentHeader,
                     QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) translate-rmg"));
    result.setTransferTimeout(30000);
    return result;
}

Result parse(const QByteArray &json) {
    Result result;
    const QJsonDocument document = QJsonDocument::fromJson(json);
    if (document.isObject()) {
        // dj=1 shape: {"sentences": [{"trans": "...", "orig": "..."}], "src": "en"}
        const QJsonObject object = document.object();
        const QJsonArray sentences = object.value(QStringLiteral("sentences")).toArray();
        for (const QJsonValue &value : sentences)
            result.text += value.toObject().value(QStringLiteral("trans")).toString();
        result.detected = object.value(QStringLiteral("src")).toString();
        return result;
    }

    if (!document.isArray())
        return result;
    const QJsonArray root = document.array();
    for (const QJsonValue &value : root.at(0).toArray()) {
        const QJsonArray segment = value.toArray();
        if (!segment.isEmpty())
            result.text += segment.at(0).toString();
    }
    if (root.size() > 2)
        result.detected = root.at(2).toString();
    return result;
}

}  // namespace GoogleTranslate

QStringList splitIntoBlocks(const QString &text, int limit) {
    if (text.size() <= limit)
        return {text};

    QStringList blocks;
    QString current;
    const QStringList sentences =
        text.split(QRegularExpression(QStringLiteral("(?<=[.!?])\\s+")), Qt::SkipEmptyParts);
    for (const QString &sentence : sentences) {
        if (sentence.size() > limit) {
            if (!current.isEmpty()) {
                blocks.append(current);
                current.clear();
            }
            blocks.append(splitWords(sentence, limit));
            continue;
        }
        const QString candidate = current.isEmpty() ? sentence : current + ' ' + sentence;
        if (candidate.size() > limit) {
            blocks.append(current);
            current = sentence;
        } else {
            current = candidate;
        }
    }
    if (!current.isEmpty())
        blocks.append(current);
    if (blocks.isEmpty())
        blocks.append(text.left(limit));
    return blocks;
}

QStringList splitIntoParagraphs(const QString &text) {
    // The captured group makes split() keep the blank lines, so the list
    // alternates content and separator, like Python's re.split with a group.
    static const QRegularExpression blankLine(QStringLiteral("(\n[ \t]*\n)"));
    QStringList parts;
    int start = 0;
    auto match = blankLine.globalMatch(text);
    while (match.hasNext()) {
        const auto found = match.next();
        parts.append(text.mid(start, found.capturedStart() - start));
        parts.append(found.captured(1));
        start = found.capturedEnd();
    }
    parts.append(text.mid(start));
    return parts;
}
