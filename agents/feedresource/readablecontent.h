/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QString>
#include <QUrl>

namespace OpusMC::Feeds
{
/**
 * Finds the main text of a web page, for showing an article's full text
 * (#460) instead of the summary its feed gives.
 *
 * Scripts, styles, forms, embedded frames, navigation, headers, footers,
 * and side columns are dropped first. Then the page's <article> with the most
 * paragraph text is taken, or its <main>, or else the element whose
 * paragraphs hold the most text, narrowed to a child that holds most of it.
 * Links and images are made absolute against @p address, the page's address
 * after redirects.
 *
 * Returns the chosen element's inner HTML, or an empty string when no part of
 * the page reads as an article. The reader still sanitizes what it shows.
 */
[[nodiscard]] QString readableContent(const QString &html, const QUrl &address);

/** Pages larger than this are not searched for an article. */
inline constexpr qsizetype maximumPageSize = 4 * 1024 * 1024;
}
