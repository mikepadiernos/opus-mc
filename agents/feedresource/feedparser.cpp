/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "feedparser.h"

#include <Syndication/DocumentSource>
#include <Syndication/Feed>
#include <Syndication/Item>
#include <Syndication/Person>
#include <Syndication/Syndication>

#include <QRegularExpression>
#include <QTimeZone>
#include <QXmlStreamReader>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Feeds
{
namespace
{
/** Syndication marks identities it derived from the item's text this way. */
constexpr auto generatedIdPrefix = "hash:"_L1;

QDateTime fromTimeT(time_t value)
{
    // Syndication reports a missing date as 0.
    return value > 0 ? QDateTime::fromSecsSinceEpoch(value, QTimeZone::UTC) : QDateTime();
}

QUrl resolve(const QUrl &base, const QString &link)
{
    const QString trimmed = link.trimmed();
    return trimmed.isEmpty() ? QUrl() : base.resolved(QUrl(trimmed));
}

QString authorOf(const Syndication::ItemPtr &item)
{
    const auto authors = item->authors();
    for (const auto &person : authors) {
        if (!person->name().isEmpty()) {
            return person->name();
        }
        if (!person->email().isEmpty()) {
            return person->email();
        }
    }
    return {};
}

/**
 * Returns the raw <link> text of each item of an RSS 0.9x or 2.0 document, in
 * order, or an empty list for other formats.
 *
 * KF6 Syndication appends a relative RSS 2.0 item link to the channel link as
 * text, which turns "/posts/a" into "https://example.test//posts/a", and its
 * RSS 2.0 classes are not public. Reading the raw value lets the link be
 * resolved like a browser would.
 */
QStringList rssItemLinks(const QByteArray &data)
{
    QXmlStreamReader xml(data);
    if (!xml.readNextStartElement() || xml.name() != "rss"_L1) {
        return {};
    }
    QStringList links;
    int itemDepth = -1;
    int depth = 1;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            ++depth;
            if (xml.name() == "item"_L1 && xml.namespaceUri().isEmpty()) {
                itemDepth = depth;
                links.append(QString());
            } else if (depth == itemDepth + 1 && xml.name() == "link"_L1 && xml.namespaceUri().isEmpty()) {
                links.last() = xml.readElementText().trimmed();
                --depth;
            }
        } else if (xml.isEndElement()) {
            if (depth == itemDepth) {
                itemDepth = -1;
            }
            --depth;
        }
    }
    return xml.hasError() ? QStringList() : links;
}

Article toArticle(const Syndication::ItemPtr &item, const QUrl &address, const QString &rawLink)
{
    Article article;
    article.title = item->title();
    article.link = resolve(address, rawLink.isNull() ? item->link() : rawLink);
    article.author = authorOf(item);
    article.published = fromTimeT(item->datePublished());
    article.updated = fromTimeT(item->dateUpdated());
    article.content = item->content();
    article.summary = item->description();

    // A generated id changes whenever the text is edited, so prefer the link.
    const QString id = item->id();
    if (id.startsWith(generatedIdPrefix) && !article.link.isEmpty()) {
        article.id = article.link.toString();
    } else {
        article.id = id;
    }
    return article;
}

/** Returns the value of @p name in an HTML start tag, unquoted and unescaped. */
QString attribute(const QString &tag, QLatin1StringView name)
{
    static const QRegularExpression pattern(uR"re((?:^|\s)([A-Za-z-]+)\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s"'>]+)))re"_s);
    for (auto it = pattern.globalMatch(tag); it.hasNext();) {
        const auto match = it.next();
        if (match.captured(1).compare(name, Qt::CaseInsensitive) != 0) {
            continue;
        }
        QString value = match.captured(2) + match.captured(3) + match.captured(4);
        value.replace(u"&amp;"_s, u"&"_s);
        return value.trimmed();
    }
    return {};
}
} // namespace

std::optional<Feed> parseFeed(const QByteArray &data, const QUrl &address)
{
    if (data.isEmpty()) {
        return std::nullopt;
    }
    const Syndication::FeedPtr parsed = Syndication::parse(Syndication::DocumentSource(data, address.toString()));
    if (!parsed) {
        return std::nullopt;
    }

    Feed feed;
    feed.title = parsed->title();
    feed.link = resolve(address, parsed->link());
    const auto items = parsed->items();
    const QStringList rawLinks = rssItemLinks(data);
    const bool useRawLinks = rawLinks.size() == items.size();
    feed.articles.reserve(items.size());
    for (qsizetype i = 0; i < items.size(); ++i) {
        feed.articles.append(toArticle(items.at(i), address, useRawLinks ? rawLinks.at(i) : QString()));
    }
    return feed;
}

QList<QUrl> discoverFeeds(const QByteArray &html, const QUrl &pageAddress)
{
    static const QRegularExpression linkTag(u"<link\\b([^>]*)>"_s, QRegularExpression::CaseInsensitiveOption);
    const QString page = QString::fromUtf8(html);
    QList<QUrl> feeds;
    for (auto it = linkTag.globalMatch(page); it.hasNext();) {
        const QString tag = it.next().captured(1);
        const QStringList rel = attribute(tag, "rel"_L1).toLower().split(u' ', Qt::SkipEmptyParts);
        const QString type = attribute(tag, "type"_L1).toLower();
        if (!rel.contains(u"alternate"_s) || (type != u"application/rss+xml"_s && type != u"application/atom+xml"_s)) {
            continue;
        }
        const QUrl feedAddress = resolve(pageAddress, attribute(tag, "href"_L1));
        if (feedAddress.isValid() && !feedAddress.isEmpty() && !feeds.contains(feedAddress)) {
            feeds.append(feedAddress);
        }
    }
    return feeds;
}
}
