/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagelistview.h"

#include <Akonadi/MessageStatus>
#include <MessageList/SearchLineCommand>
#include <MessageList/SearchMessageByButtons>

#include <QList>
#include <QString>

namespace KMail
{
/** Where a plain search word is looked for: messagelib's "Search in" buttons below the search field. */
using SearchOptions = MessageList::Core::SearchMessageByButtons::SearchOptions;

/**
 * messagelib's parsed search line as the interface's terms (#401). The
 * parser's own states, which are not terms, are left out.
 */
[[nodiscard]] QList<MessageListView::SearchTerm> searchTermsFromCommands(const QList<MessageList::Core::SearchLineCommand::SearchLineInfo> &commands);

/**
 * The terms of the search field's @p text, as messagelib's quick search reads
 * it: nothing below three characters (five in quotes), and a lone plain text
 * looked for where @p options says, such as only in the subject.
 */
[[nodiscard]] QList<MessageListView::SearchTerm> searchTermsFromText(const QString &text, SearchOptions options);

/**
 * Which messages a message list shows for its search terms and status
 * filters (#401), from the headers and flags the list already has. The Opus
 * MC list filters its rows with it.
 *
 * It matches as messagelib's quick search does without its full-text index:
 * - Status filters and is: and has: terms: the message has every one.
 * - Plain words, each of three or more characters: all of them in one of the
 *   subject, the sender, or the recipients (To), or where a lone plain text
 *   was sent by the "Search in" buttons (searchTermsFromText()).
 * - subject:, from:, to:, cc:, bcc:: the header contains the text.
 * Case and accents are ignored. body: (which needs the full-text index),
 * category:, and the size and date terms do not narrow the list; messagelib's
 * list also leaves the size and date terms to Search Messages.
 */
class MessageSearchFilter
{
public:
    MessageSearchFilter() = default;
    MessageSearchFilter(const QList<MessageListView::SearchTerm> &terms, const QList<Akonadi::MessageStatus> &statuses);

    /** Whether every message matches, so the list need not ask. */
    [[nodiscard]] bool isEmpty() const;
    [[nodiscard]] bool matches(const Akonadi::Item &item) const;

    [[nodiscard]] QList<MessageListView::SearchTerm> terms() const;
    [[nodiscard]] QList<Akonadi::MessageStatus> statuses() const;

    [[nodiscard]] bool operator==(const MessageSearchFilter &other) const = default;

private:
    QList<MessageListView::SearchTerm> mTerms;
    QList<Akonadi::MessageStatus> mStatuses;
};
}
