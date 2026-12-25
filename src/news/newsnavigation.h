/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QModelIndex>

#include <functional>

class QAbstractItemModel;

/**
 * Stepping through the News workspace's lists from the keyboard (#323): the
 * next or previous article, unread article, or feed.
 */
namespace KMail::NewsNavigation
{
using Accept = std::function<bool(const QModelIndex &)>;

/**
 * Returns the row after @p from (@p step 1) or before it (@p step -1) among
 * the top-level rows of @p model that @p accept takes, or -1 when there is
 * none. From -1, it starts at the first row going forward and at the last
 * going back. An empty @p accept takes every row.
 */
[[nodiscard]] int nextRow(const QAbstractItemModel *model, int from, int step, const Accept &accept = {});

/**
 * Returns the index after or before @p from in the tree order of @p model,
 * children after their parent and collapsed branches included, that @p accept
 * takes, or an invalid index when there is none. From an invalid index, it
 * starts at the beginning going forward and at the end going back.
 */
[[nodiscard]] QModelIndex nextInTree(const QAbstractItemModel *model, const QModelIndex &from, int step, const Accept &accept = {});

/**
 * Returns the rows that scrolled past the top of a list when its first
 * visible row went from @p previousTop to @p top (#341): none when it went
 * back up, or when either is unknown (-1).
 */
[[nodiscard]] QList<int> scrolledPast(int previousTop, int top);
}
