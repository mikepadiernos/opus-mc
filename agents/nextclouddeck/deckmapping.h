/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "nextclouddeckclient.h"

#include <KCalendarCore/Todo>

namespace OpusMC::NextcloudDeck
{
/** The custom property application and keys a to-do keeps its card's stack under. */
inline constexpr char propertyApp[] = "OPUS-MC";
inline constexpr char stackIdKey[] = "DECK-STACK-ID";
inline constexpr char stackTitleKey[] = "DECK-STACK";

/** Returns whether a stack titled @p title holds finished cards, on servers without the done field. */
[[nodiscard]] bool isDoneStack(const QString &title);

/**
 * Where a card is on the server, and which version of it an item holds, as
 * an item's remote revision: "board:stack:lastModified:etag".
 */
struct CardRevision {
    qint64 boardId = 0;
    qint64 stackId = 0;
    /** The card's lastModified when it was last read; a change is based on it. */
    qint64 lastModified = 0;
    QString etag;

    [[nodiscard]] QString toString() const;
    [[nodiscard]] static CardRevision fromString(const QString &revision);
    [[nodiscard]] static CardRevision of(qint64 boardId, const Card &card);
};

/** Returns a stable to-do UID for card @p cardId on @p host. */
[[nodiscard]] QString cardUid(const QString &host, qint64 cardId);

/**
 * Returns @p card, in @p stack, as a to-do with @p uid: its title, Markdown
 * description, due date, done state, and labels as categories. The card is
 * done when Deck marked it so, or, on servers before Deck 1.12, when its
 * stack is a "Done" one. The stack's id and title are kept as custom
 * properties, so moving the card in Deck shows here.
 */
[[nodiscard]] KCalendarCore::Todo::Ptr todoFromCard(const Card &card, const Stack &stack, const QString &uid);

/**
 * Sets what Deck keeps of @p card on @p todo, as todoFromCard() does, and
 * leaves the rest, such as priority, reminders, and start date, as it is.
 */
void applyCard(const KCalendarCore::Todo::Ptr &todo, const Card &card, const Stack &stack);

/**
 * Returns @p base, the card as the server has it, with @p todo's title,
 * description, due date, and done state. A to-do without a title takes the
 * first line of its description. Owner, type, order, and stack stay as in
 * @p base.
 */
[[nodiscard]] Card cardFromTodo(const KCalendarCore::Todo::Ptr &todo, const Card &base);

/** The stack @p todo was last seen in, or 0. */
[[nodiscard]] qint64 stackIdOf(const KCalendarCore::Todo::Ptr &todo);

/**
 * Returns the stack a card should be in, among @p stacks (in order): the
 * @p preferred one, or the first when it is not there. On servers without
 * the done field (@p hasDone false), a @p completed card goes to the first
 * "Done" stack, and an open one leaves it for the first other stack. Returns
 * 0 when @p stacks is empty.
 */
[[nodiscard]] qint64 targetStack(bool completed, const QList<Stack> &stacks, qint64 preferred, bool hasDone);

/** The to-do in an item's iCalendar payload, or nullptr. */
[[nodiscard]] KCalendarCore::Todo::Ptr todoFromICal(const QByteArray &data);
[[nodiscard]] QByteArray toICal(const KCalendarCore::Todo::Ptr &todo);
} // namespace OpusMC::NextcloudDeck
