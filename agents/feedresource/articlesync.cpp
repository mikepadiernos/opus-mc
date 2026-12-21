/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "articlesync.h"

#include <QDateTime>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Feeds
{
namespace
{
QString dateText(const QDateTime &date)
{
    return date.isValid() ? date.toUTC().toString(Qt::ISODate) : QString();
}
} // namespace

QByteArray encodeArticle(const Article &article)
{
    const QJsonObject object{
        {u"id"_s, article.id},
        {u"title"_s, article.title},
        {u"link"_s, article.link.toString()},
        {u"author"_s, article.author},
        {u"published"_s, dateText(article.published)},
        {u"updated"_s, dateText(article.updated)},
        {u"content"_s, article.content},
        {u"summary"_s, article.summary},
    };
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

std::optional<Article> decodeArticle(const QByteArray &payload)
{
    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (!document.isObject() || !document.object().contains("id"_L1)) {
        return std::nullopt;
    }
    const QJsonObject object = document.object();
    Article article;
    article.id = object.value("id"_L1).toString();
    article.title = object.value("title"_L1).toString();
    article.link = QUrl(object.value("link"_L1).toString());
    article.author = object.value("author"_L1).toString();
    article.published = QDateTime::fromString(object.value("published"_L1).toString(), Qt::ISODate);
    article.updated = QDateTime::fromString(object.value("updated"_L1).toString(), Qt::ISODate);
    article.content = object.value("content"_L1).toString();
    article.summary = object.value("summary"_L1).toString();
    return article;
}

Akonadi::Item::List articleChanges(const Akonadi::Item::List &existing, const Feed &feed)
{
    QHash<QString, Akonadi::Item> stored;
    for (const Akonadi::Item &item : existing) {
        stored.insert(item.remoteId(), item);
    }

    Akonadi::Item::List changes;
    QSet<QString> seen;
    for (const Article &article : feed.articles) {
        if (article.id.isEmpty() || seen.contains(article.id)) {
            continue;
        }
        seen.insert(article.id);
        const QByteArray payload = encodeArticle(article);
        const auto it = stored.constFind(article.id);
        if (it == stored.cend()) {
            Akonadi::Item item(articleMimeType);
            item.setRemoteId(article.id);
            item.setPayload(payload);
            changes.append(item);
        } else if (!it->hasPayload<QByteArray>() || it->payload<QByteArray>() != payload) {
            // Copy the stored item, so its id and flags are kept.
            Akonadi::Item item = *it;
            item.setPayload(payload);
            changes.append(item);
        }
    }
    return changes;
}

Akonadi::Item::List articlesToPurge(const Akonadi::Item::List &existing, const Feed &feed, int keepRead)
{
    if (keepRead <= 0) {
        return {};
    }
    QSet<QString> listed;
    for (const Article &article : feed.articles) {
        listed.insert(article.id);
    }
    struct Candidate {
        Akonadi::Item item;
        QDateTime date;
    };
    QList<Candidate> read;
    for (const Akonadi::Item &item : existing) {
        if (!item.hasFlag(QByteArrayLiteral("\\SEEN")) || item.hasFlag(QByteArrayLiteral("\\FLAGGED"))) {
            continue;
        }
        QDateTime date;
        if (item.hasPayload<QByteArray>()) {
            if (const auto article = decodeArticle(item.payload<QByteArray>())) {
                date = article->published.isValid() ? article->published : article->updated;
            }
        }
        read.append({item, date});
    }
    if (read.size() <= keepRead) {
        return {};
    }
    std::stable_sort(read.begin(), read.end(), [](const Candidate &left, const Candidate &right) {
        if (left.date.isValid() != right.date.isValid()) {
            return left.date.isValid();
        }
        if (left.date != right.date) {
            return left.date > right.date;
        }
        return left.item.id() > right.item.id();
    });
    Akonadi::Item::List purged;
    for (qsizetype i = keepRead; i < read.size(); ++i) {
        if (!listed.contains(read.at(i).item.remoteId())) {
            purged.append(read.at(i).item);
        }
    }
    return purged;
}
}
