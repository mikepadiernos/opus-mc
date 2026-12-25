/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QUrl>

#include <optional>

namespace OpusMC::Feeds
{
/** One entry of an RSS or Atom feed, as the reader shows it. */
struct Article {
    /**
     * Stable identity within the feed: the item's GUID or Atom id, else its
     * link, else a hash of its text. An edited article keeps its identity, so
     * an update replaces it instead of adding a duplicate.
     */
    QString id;
    QString title;
    /** Absolute address of the article's web page; empty when the feed has none. */
    QUrl link;
    /** First author's name, or address when the feed gives no name. */
    QString author;
    /** Publication time in UTC; invalid when the feed gives none. */
    QDateTime published;
    /** Last change time in UTC; invalid when the feed gives none. */
    QDateTime updated;
    /** Full content (RSS content:encoded or Atom content); may be empty. */
    QString content;
    /** Summary or description; may be empty. */
    QString summary;
    /**
     * The main text of the article's web page, for a feed that shows full
     * text (#460); empty until it is downloaded. Kept across updates.
     */
    QString fullText;
};

/** A parsed RSS or Atom document. */
struct Feed {
    QString title;
    /** Absolute address of the site the feed belongs to; may be empty. */
    QUrl link;
    QList<Article> articles;
};

/**
 * Parses an RSS 0.9x, 1.0, or 2.0, or Atom document with KF6 Syndication.
 *
 * Relative links are resolved against @p address, the address the document
 * was fetched from.
 *
 * @param data the raw document.
 * @param address where the document came from; used as the base for links.
 * @return the feed, or std::nullopt when @p data is not an RSS or Atom document.
 */
[[nodiscard]] std::optional<Feed> parseFeed(const QByteArray &data, const QUrl &address);

/**
 * Finds the RSS and Atom feeds a web page advertises with
 * <link rel="alternate" type="application/rss+xml"> or "application/atom+xml".
 *
 * @param html the page's HTML.
 * @param pageAddress the page's address; relative feed addresses are resolved
 *        against it.
 * @return absolute feed addresses in document order, without duplicates;
 *         empty when the page advertises none.
 */
[[nodiscard]] QList<QUrl> discoverFeeds(const QByteArray &html, const QUrl &pageAddress);
}
