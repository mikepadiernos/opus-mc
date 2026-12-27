/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Incidence>

#include <QByteArray>
#include <QSet>
#include <QString>

/**
 * iCalendar (.ics) files for the Calendar workspace (#511): what a file
 * holds, which of it a calendar does not have yet, and the file for a set of
 * events. Nothing here touches a calendar; the workspace adds the new entries
 * through Akonadi, so an import never changes or replaces what is there.
 */
namespace KMail::IcsTransfer
{
struct Reading {
    /** Whether the data is iCalendar at all. */
    bool valid = false;
    /** Its events and tasks, with each repeating event's changed occurrences. */
    KCalendarCore::Incidence::List incidences;
    /** Entries the calendar cannot hold, such as journal entries. */
    int unsupported = 0;
};

/** Reads the events and tasks of iCalendar @p data. */
[[nodiscard]] Reading read(const QByteArray &data);

struct Plan {
    /** Entries whose UID the calendar does not have, in file order. */
    KCalendarCore::Incidence::List toAdd;
    /** Entries skipped because an entry with their UID is there already. */
    int alreadyThere = 0;
};

/** Returns which of @p incoming to add to a calendar that has @p existingUids. */
[[nodiscard]] Plan plan(const KCalendarCore::Incidence::List &incoming, const QSet<QString> &existingUids);

/** Returns @p incidences as an iCalendar file. */
[[nodiscard]] QByteArray write(const KCalendarCore::Incidence::List &incidences);
}
