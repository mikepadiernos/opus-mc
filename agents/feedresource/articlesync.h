/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedparser.h"

#include <Akonadi/Item>

#include <optional>

namespace OpusMC::Feeds
{
/** MIME type of article items in Akonadi. */
inline constexpr QLatin1StringView articleMimeType("application/x-vnd.opus-mc.feed-article");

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
}
