/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Attendee>
#include <KCalendarCore/Calendar>
#include <KCalendarCore/Incidence>
#include <KCalendarCore/Person>

#include <QDate>
#include <QStringList>

/**
 * Invitations in Calendar (#578, #454): who an event invites, your own
 * answer, answering, and inviting people. @p emails are your addresses,
 * compared without regard to case. An answer or a change to who is invited
 * only changes the event; a CalDAV server such as Nextcloud passes it on when
 * the account syncs. The app sends no email of its own.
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

/** A person's name, or their address when they have none. */
[[nodiscard]] QString who(const KCalendarCore::Person &person);
[[nodiscard]] QString who(const KCalendarCore::Attendee &attendee);

/** Who a change to an event invites, and who it no longer invites. */
struct Changes {
    KCalendarCore::Attendee::List added;
    KCalendarCore::Attendee::List removed;

    [[nodiscard]] bool isEmpty() const
    {
        return added.isEmpty() && removed.isEmpty();
    }
};

/**
 * The attendees @p after adds to and removes from @p before, matched by
 * address without regard to case. A null @p before is a new event.
 */
[[nodiscard]] Changes changes(const KCalendarCore::Incidence::Ptr &before, const KCalendarCore::Incidence::Ptr &after);
[[nodiscard]] Changes changes(const KCalendarCore::Attendee::List &before, const KCalendarCore::Attendee::List &after);

/** Returns whether you organize @p incidence: it has no organizer yet, or one of @p emails is its organizer's. */
[[nodiscard]] bool organizedByYou(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails);

/**
 * The organizer of @p incidence once it invites people: its organizer, given
 * the name of your identity with that address when it has none, or, when it
 * has no organizer yet, the first of @p identities (your default one).
 */
[[nodiscard]] KCalendarCore::Person organizerFor(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Person::List &identities);

/** How a calendar passes on who is invited. */
enum class Delivery {
    /** A CalDAV server, such as Nextcloud, sends the invitations when the event syncs. */
    Server,
    /** The calendar is only on this computer, so no one is told. */
    ThisComputer,
    /** Another kind of account, which decides itself. */
    Account,
};

/** How the calendars of the Akonadi resource @p resource pass on invitations. */
[[nodiscard]] Delivery deliveryFor(const QString &resource);

/** The question asked before saving a change to who is invited. */
struct Question {
    QString text;
    QString detail;
    /** The button that saves, such as "Send". */
    QString confirm;
    /** The button that goes back to the event, such as "Don't Send". */
    QString decline;
};

/** The question to ask before saving @p changes to a calendar that passes them on as @p delivery says. */
[[nodiscard]] Question askBeforeSaving(const Changes &changes, Delivery delivery);
} // namespace KMail::Invitations
