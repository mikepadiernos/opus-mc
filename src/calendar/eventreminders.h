/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Incidence>

#include <QList>
#include <QString>

#include <limits>
#include <optional>

/**
 * An event's reminder (#334): one alarm at an offset from its start, which
 * KDE's reminder service shows from the local copy of the calendar. A task's
 * reminder (#343) is at an offset from its due date instead.
 */
namespace KMail::EventReminders
{
/** No reminder. */
constexpr int none = std::numeric_limits<int>::min();

struct Choice {
    /** Minutes from the start; negative is before it, and none is no reminder. */
    int offset = none;
    QString label;
};

/**
 * Returns the reminders offered, starting with none: minutes to days before a
 * timed event, or a time of day on or before the day of an all-day event.
 */
[[nodiscard]] QList<Choice> choices(bool allDay);

/**
 * Returns the offset in minutes of @p incidence's reminder from its start, or
 * a task's due date,
 * none when it has no reminder, or nothing when its reminders are other than
 * one at an offset from the start, such as several, or one at a fixed time.
 */
[[nodiscard]] std::optional<int> offsetOf(const KCalendarCore::Incidence::Ptr &incidence);

/** Replaces the reminders of @p incidence with one at @p offset minutes from its start, or a task's due date, or with none. */
void setOffset(const KCalendarCore::Incidence::Ptr &incidence, int offset);

/**
 * Returns the offsets of every reminder of @p incidence, earliest first and
 * empty when it has none (#454), or nothing when one of them is other than
 * at an offset from the start, such as at a fixed time or repeating.
 */
[[nodiscard]] std::optional<QList<int>> offsetsOf(const KCalendarCore::Incidence::Ptr &incidence);

/** Replaces the reminders of @p incidence with one at each of @p offsets, leaving out none and repeats. */
void setOffsets(const KCalendarCore::Incidence::Ptr &incidence, const QList<int> &offsets);

/** Describes a reminder at @p offset, such as "15 minutes before" or "The day before at 09:00". */
[[nodiscard]] QString describe(int offset, bool allDay);
}
