/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Attendee>
#include <KCalendarCore/Calendar>
#include <KCalendarCore/Incidence>

#include <QDate>
#include <QStringList>

/**
 * Invitations in Calendar (#578): who an event invites, your own answer, and
 * answering. @p emails are your addresses, compared without regard to case.
 * An answer only changes the event; a CalDAV server such as Nextcloud passes
 * it on to the organizer when the account syncs.
 */
namespace KMail::Invitations
{
/** Your attendee entry in @p incidence, or a null one when you are not invited, or are its organizer. */
[[nodiscard]] KCalendarCore::Attendee yourAttendance(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails);

/** Returns whether @p incidence invites you and still waits for your answer. */
[[nodiscard]] bool awaitsYourAnswer(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails);

/**
 * Sets your answer in @p incidence to @p answer (Accepted, Tentative, or
 * Declined); returns false, changing nothing, when it does not invite you.
 */
bool answer(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails, KCalendarCore::Attendee::PartStat answer);

/**
 * Counts the events of @p calendar waiting for your answer that take place
 * from @p today for @p days days, such as the agenda's range; a repeating
 * event counts once.
 */
[[nodiscard]] int awaitingCount(const KCalendarCore::Calendar::Ptr &calendar, const QStringList &emails, QDate today, int days);

/** The name of an answer, such as "Accepted" or "Not answered yet". */
[[nodiscard]] QString answerName(KCalendarCore::Attendee::PartStat status);

/** The organizer and attendees of @p incidence as lines such as "Ada Lovelace (Accepted)"; empty when it invites no one. */
[[nodiscard]] QStringList attendeeLines(const KCalendarCore::Incidence::Ptr &incidence);
} // namespace KMail::Invitations
