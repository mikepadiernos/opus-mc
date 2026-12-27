/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Todo>

#include <QList>
#include <QString>

/**
 * The Tasks board (#516): the same tasks in columns by status, priority, or
 * tag, and the change moving a task to another column makes. Cards are only
 * arranged here; nothing about the board is saved with the tasks.
 */
namespace KMail::TaskBoard
{
enum class Grouping {
    Status,
    Priority,
    Tag,
};

struct Column {
    /**
     * What the column stands for: a status or priority name, a tag as first
     * spelled, or empty for the tasks without a tag.
     */
    QString key;
    QString title;
    /** Its tasks, by due date, then priority, then title. */
    KCalendarCore::Todo::List todos;
};

/**
 * Returns the columns for @p todos by @p grouping. Every status and priority
 * has a column; tags have one each, compared ignoring case, then "No Tag".
 * A task with several tags is in each of their columns.
 */
[[nodiscard]] QList<Column> columns(const KCalendarCore::Todo::List &todos, Grouping grouping);

/**
 * Returns a copy of @p todo moved from the column @p from to the column @p to,
 * or null when that changes nothing. Moving between tags replaces the one tag
 * and keeps the others.
 */
[[nodiscard]] KCalendarCore::Todo::Ptr moved(const KCalendarCore::Todo::Ptr &todo, Grouping grouping, const QString &from, const QString &to);

/** The name a grouping is saved as, and the grouping a saved name stands for (Status for others). */
[[nodiscard]] QString groupingName(Grouping grouping);
[[nodiscard]] Grouping groupingNamed(const QString &name);
}
