/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "invitations.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/Recurrence>
#include <KLocalizedString>

#include <QTimeZone>

namespace KMail::Invitations
{
namespace
{
bool isYours(const QString &email, const QStringList &emails)
{
    return !email.isEmpty() && emails.contains(email.trimmed(), Qt::CaseInsensitive);
}

/** Whether @p incidence takes place, or goes on, between @p start and @p end. */
bool happensBetween(const KCalendarCore::Incidence::Ptr &incidence, const QDateTime &start, const QDateTime &end)
{
    if (incidence->recurs()) {
        // The next time it starts, or an occurrence that began earlier and goes on.
        const QDateTime next = incidence->recurrence()->getNextDateTime(start.addSecs(-1));
        if (next.isValid() && next < end) {
            return true;
        }
        const QDateTime previous = incidence->recurrence()->getPreviousDateTime(start);
        if (!previous.isValid()) {
            return false;
        }
        const qint64 length = incidence->dtStart().secsTo(incidence->dateTime(KCalendarCore::Incidence::RoleEnd));
        return previous.addSecs(std::max<qint64>(length, 0)) > start;
    }
    QDateTime ends = incidence->dateTime(KCalendarCore::Incidence::RoleEnd);
    if (!ends.isValid()) {
        ends = incidence->dtStart();
    }
    if (incidence->allDay()) {
        // All-day ends are inclusive dates.
        return incidence->dtStart().date() < end.date() && ends.date() >= start.date();
    }
    return incidence->dtStart() < end && ends > start;
}
}

KCalendarCore::Attendee yourAttendance(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails)
{
    if (!incidence || isYours(incidence->organizer().email(), emails)) {
        return {};
    }
    const KCalendarCore::Attendee::List attendees = incidence->attendees();
    for (const KCalendarCore::Attendee &attendee : attendees) {
        if (isYours(attendee.email(), emails)) {
            return attendee;
        }
    }
    return {};
}

bool awaitsYourAnswer(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails)
{
    if (!incidence || incidence->status() == KCalendarCore::Incidence::StatusCanceled) {
        return false;
    }
    const KCalendarCore::Attendee yours = yourAttendance(incidence, emails);
    return !yours.isNull() && yours.status() == KCalendarCore::Attendee::NeedsAction;
}

bool answer(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails, KCalendarCore::Attendee::PartStat answer)
{
    if (!incidence || yourAttendance(incidence, emails).isNull()) {
        return false;
    }
    KCalendarCore::Attendee::List attendees = incidence->attendees();
    for (KCalendarCore::Attendee &attendee : attendees) {
        if (isYours(attendee.email(), emails)) {
            attendee.setStatus(answer);
            // Answered: no reply is asked for any more.
            attendee.setRSVP(false);
        }
    }
    incidence->setAttendees(attendees);
    return true;
}

int awaitingCount(const KCalendarCore::Calendar::Ptr &calendar, const QStringList &emails, QDate today, int days)
{
    if (!calendar || emails.isEmpty()) {
        return 0;
    }
    const QTimeZone zone = QTimeZone::systemTimeZone();
    const QDateTime start(today, QTime(0, 0), zone);
    const QDateTime end(today.addDays(days), QTime(0, 0), zone);
    int found = 0;
    const KCalendarCore::Event::List events = calendar->events();
    for (const KCalendarCore::Event::Ptr &event : events) {
        // An exception for one occurrence counts with its series.
        if (event->hasRecurrenceId()) {
            continue;
        }
        if (awaitsYourAnswer(event, emails) && happensBetween(event, start, end)) {
            ++found;
        }
    }
    return found;
}

QString answerName(KCalendarCore::Attendee::PartStat status)
{
    switch (status) {
    case KCalendarCore::Attendee::Accepted:
        return i18nc("@item an invitation answer", "Accepted");
    case KCalendarCore::Attendee::Declined:
        return i18nc("@item an invitation answer", "Declined");
    case KCalendarCore::Attendee::Tentative:
        return i18nc("@item an invitation answer", "Maybe");
    case KCalendarCore::Attendee::Delegated:
        return i18nc("@item an invitation answer", "Delegated");
    case KCalendarCore::Attendee::NeedsAction:
        return i18nc("@item an invitation answer", "Not answered yet");
    case KCalendarCore::Attendee::Completed:
    case KCalendarCore::Attendee::InProcess:
    case KCalendarCore::Attendee::None:
        break;
    }
    return i18nc("@item an invitation answer", "Unknown");
}

QStringList attendeeLines(const KCalendarCore::Incidence::Ptr &incidence)
{
    QStringList lines;
    if (!incidence) {
        return lines;
    }
    const KCalendarCore::Attendee::List attendees = incidence->attendees();
    for (const KCalendarCore::Attendee &attendee : attendees) {
        const QString who = attendee.name().isEmpty() ? attendee.email() : attendee.name();
        lines.append(i18nc("@item %1 is a person, %2 their answer", "%1 (%2)", who, answerName(attendee.status())));
    }
    return lines;
}
} // namespace KMail::Invitations
