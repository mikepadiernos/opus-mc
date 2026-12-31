/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "../widgets/messagelistview.h"

#include <MailCommon/SearchPattern>

#include <QDate>
#include <QStringList>

namespace KMail
{
/**
 * The full search's conditions for the message list's search terms, for
 * Search Messages from a quick search (#401).
 *
 * A term the full search has no condition for, or whose argument it cannot
 * read, is left out and listed, so the user can be told rather than lose it
 * silently.
 */
struct FullSearchFromQuickSearch {
    MailCommon::SearchPattern pattern;
    /** The terms left out, each as typed and followed by why. */
    QStringList leftOut;
};

/**
 * Maps @p terms to full search conditions. older_than and newer_than count
 * back from @p today.
 *
 * Sizes are bytes, or K, M, or G in steps of 1024, up to 2G. Periods are days,
 * or d, w, m, or y. Dates are ISO dates. Tags and is:encrypted are left out:
 * the full search cannot search them.
 */
[[nodiscard]] FullSearchFromQuickSearch fullSearchFromQuickSearch(const QList<MessageListView::SearchTerm> &terms, QDate today);

/** The notice that lists @p leftOut, as rich text, or an empty string when nothing was left out. */
[[nodiscard]] QString leftOutTermsNotice(const QStringList &leftOut);
}
