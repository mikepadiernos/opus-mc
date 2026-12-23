/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "recurrenceedit.h"

#include <KCalendarCore/Calendar>
#include <KCalendarCore/Recurrence>

namespace KMail::RecurrenceEdit
{
KCalendarCore::Event::Ptr withoutOccurrence(const KCalendarCore::Event::Ptr &series, const QDateTime &occurrence)
{
    if (!series) {
        return {};
    }
    KCalendarCore::Event::Ptr changed(series->clone());
    if (changed->allDay()) {
        changed->recurrence()->addExDate(occurrence.date());
    } else {
        // In the series' own time zone, as its occurrences are.
        changed->recurrence()->addExDateTime(occurrence.toTimeZone(series->dtStart().timeZone()));
    }
    return changed;
}

KCalendarCore::Event::Ptr occurrenceException(const KCalendarCore::Event::Ptr &series, const QDateTime &occurrence)
{
    if (!series) {
        return {};
    }
    const QDateTime recurrenceId = series->allDay() ? QDateTime(occurrence.date().startOfDay()) : occurrence.toTimeZone(series->dtStart().timeZone());
    return KCalendarCore::Calendar::createException(series, recurrenceId).dynamicCast<KCalendarCore::Event>();
}
}
