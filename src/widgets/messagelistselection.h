/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QModelIndex>
#include <QModelIndexList>
#include <QString>

#include <functional>

class QTreeView;

namespace KMail::MessageListSelection
{
/**
 * Thread and selection commands for the message list, written against the
 * list's public QTreeView and model so they need no private messagelib API.
 *
 * Message rows answer the Akonadi item-id role (Qt::UserRole + 1); group
 * headers, such as "Today", do not and are never selected. A thread is a
 * message whose parent is not a message, with every message below it.
 */

/** Role that only message rows answer. */
inline constexpr int itemIdRole = Qt::UserRole + 1;

[[nodiscard]] bool isMessage(const QModelIndex &index);

/** Returns the first message of the thread @p message belongs to. */
[[nodiscard]] QModelIndex threadRoot(const QModelIndex &message);

/** Returns @p root and every message below it, in model order. */
[[nodiscard]] QModelIndexList threadMessages(const QModelIndex &root);

/**
 * Returns the first message of the thread after (or, with @p forward false,
 * before) the one @p current belongs to, across group headers; invalid at
 * either end of the list.
 */
[[nodiscard]] QModelIndex adjacentThread(const QModelIndex &current, bool forward);

/**
 * Returns @p subject without reply and forward prefixes (Re:, Fwd:, Fw:, AW:,
 * WG:, SV:, VS:, also with a [n] count), with spaces collapsed and case folded,
 * so replies and forwards compare equal to the original.
 */
[[nodiscard]] QString normalizedSubject(const QString &subject);

/** Returns every message whose subject matches @p message's, using @p subjectOf to read subjects. */
[[nodiscard]] QModelIndexList similarMessages(const QModelIndex &message, const std::function<QString(const QModelIndex &)> &subjectOf);

/** Returns the messages the user can see: those whose ancestors are all expanded. */
[[nodiscard]] QModelIndexList visibleMessages(const QTreeView *view);

/** Selects @p messages as whole rows, replacing the selection, and makes @p current the current row. */
void select(QTreeView *view, const QModelIndexList &messages, const QModelIndex &current);

/**
 * Selects the visible messages that are not selected and deselects everything
 * else, keeping the current row.
 */
void invertSelection(QTreeView *view);
} // namespace KMail::MessageListSelection
