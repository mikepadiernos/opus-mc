/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDateTime>
#include <QStringList>

namespace KMail
{
/**
 * The Notes filter (#521): tags, all or any of them, open checklist items,
 * links to other notes, and when a note changed. Each part that is set must
 * match; an empty filter lets every note through.
 */
struct NoteFilter {
    enum class Changed {
        Any,
        Today,
        PastWeek,
        PastMonth,
    };

    /** Tags as listed, such as "project/opus"; nested tags count for the tags above them. */
    QStringList tags;
    /** Whether a note needs all the tags, or any of them. */
    bool matchAll = true;
    /** Only notes with an unticked checklist item, such as "- [ ] Call Ada". */
    bool openTasks = false;
    /** Only notes that link to another note, such as [[Plan]]. */
    bool links = false;
    Changed changed = Changed::Any;

    /** How many parts are set; the tags count as one. */
    [[nodiscard]] int activeCount() const;
    [[nodiscard]] bool isEmpty() const
    {
        return activeCount() == 0;
    }
    /** Returns whether the note with @p markdown, last changed at @p modified, matches on @p today. */
    [[nodiscard]] bool accepts(const QString &markdown, const QDateTime &modified, QDate today) const;

    /** Returns whether @p markdown has an unticked checklist item outside code blocks. */
    [[nodiscard]] static bool hasOpenTask(const QString &markdown);

    bool operator==(const NoteFilter &other) const = default;
};
} // namespace KMail
