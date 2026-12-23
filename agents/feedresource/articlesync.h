/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedparser.h"
#include "feedstore.h"

#include <Akonadi/Item>

#include <optional>

namespace OpusMC::Feeds
{
/** MIME type of article items in Akonadi. */
inline constexpr QLatin1StringView articleMimeType("application/x-vnd.opus-mc.feed-article");

/** Akonadi flags for read articles, and for new articles a feed's filters marked read. */
inline constexpr QByteArrayView articleReadFlag{"\\SEEN"};
inline constexpr QByteArrayView articleFilteredFlag{"$FILTERED"};

/** Whether @p article's title, text, or address contains one of @p filters, ignoring case. */
[[nodiscard]] bool matchesFilters(const Article &article, const QStringList &filters);

/** Encodes @p article as the item payload (compact JSON with stable key order). */
[[nodiscard]] QByteArray encodeArticle(const Article &article);

/** Decodes an item payload; std::nullopt when it is not an encoded article. */
[[nodiscard]] std::optional<Article> decodeArticle(const QByteArray &payload);

/**
 * Compares a fresh download of a feed with the items already stored for it.
 *
 * @param existing the feed's items, with remote ids, flags, and payloads.
 * @param feed the parsed download.
 * @return the items to pass to ResourceBase::itemsRetrievedIncremental(): an
 *         unread item for each new article, and each existing item whose
 *         article changed, with its new payload and its flags kept. Unchanged
 *         articles, and articles the feed no longer lists, are left out, so
 *         history and read and starred state survive updates. Only the first
 *         article with a given identity counts.
 */
[[nodiscard]] Akonadi::Item::List articleChanges(const Akonadi::Item::List &existing, const Feed &feed);

/**
 * As above, applying a feed's @p settings at @p now: a new article that
 * matches a filter arrives read and flagged as filtered, one older than
 * markReadAfterDays arrives read, and a changed article becomes unread again
 * when updatedBecomesUnread is set.
 */
[[nodiscard]] Akonadi::Item::List articleChanges(const Akonadi::Item::List &existing, const Feed &feed, const FeedSettings &settings, const QDateTime &now);

/** Read articles each feed keeps unless KeepReadArticles says otherwise. */
inline constexpr int defaultKeepReadArticles = 200;

/**
 * Chooses the stored articles to delete after a successful update, so a feed's
 * storage stays bounded, like Nextcloud News's auto-purge.
 *
 * Read, unstarred articles are ranked newest first (by publication time, else
 * update time; undated ones count as the oldest). Those beyond the first
 * @p keepRead are deleted, but only when @p feed no longer lists them, so a
 * deleted article cannot return as new. Unread and starred articles are always
 * kept, and @p keepRead of 0 or less keeps everything.
 */
[[nodiscard]] Akonadi::Item::List articlesToPurge(const Akonadi::Item::List &existing, const Feed &feed, int keepRead);
}
