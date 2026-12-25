/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Event>

#include <QDateTime>

/**
 * Changing one occurrence of a repeating event (#332), as RFC 5545 has it:
 * leaving the date out of the series, or replacing that date with an
 * exception that carries its recurrence id.
 */
namespace KMail::RecurrenceEdit
{
/**
 * Returns a copy of @p series that leaves out the occurrence starting at
 * @p occurrence: the date for an all-day event, the time otherwise.
 */
[[nodiscard]] KCalendarCore::Event::Ptr withoutOccurrence(const KCalendarCore::Event::Ptr &series, const QDateTime &occurrence);

/**
 * Returns an exception for the occurrence of @p series that starts at
 * @p occurrence: the same event on that date only, with @p occurrence as its
 * recurrence id and no repetition, to be stored beside the series.
 */
[[nodiscard]] KCalendarCore::Event::Ptr occurrenceException(const KCalendarCore::Event::Ptr &series, const QDateTime &occurrence);
}
