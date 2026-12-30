/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "invitations.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/Recurrence>
#include <KLocalizedString>

#include <QLocale>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail::Invitations
{
namespace
{
bool isYours(const QString &email, const QStringList &emails)
{
    return !email.isEmpty() && emails.contains(email.trimmed(), Qt::CaseInsensitive);
}

bool contains(const KCalendarCore::Attendee::List &attendees, const QString &email)
{
    return std::any_of(attendees.cbegin(), attendees.cend(), [&email](const KCalendarCore::Attendee &attendee) {
        return attendee.email().trimmed().compare(email.trimmed(), Qt::CaseInsensitive) == 0;
    });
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
        lines.append(i18nc("@item %1 is a person, %2 their answer", "%1 (%2)", who(attendee), answerName(attendee.status())));
    }
    return lines;
}

QString who(const KCalendarCore::Person &person)
{
    return person.name().isEmpty() ? person.email() : person.name();
}

QString who(const KCalendarCore::Attendee &attendee)
{
    return attendee.name().isEmpty() ? attendee.email() : attendee.name();
}

Changes changes(const KCalendarCore::Incidence::Ptr &before, const KCalendarCore::Incidence::Ptr &after)
{
    return changes(before ? before->attendees() : KCalendarCore::Attendee::List(), after ? after->attendees() : KCalendarCore::Attendee::List());
}

Changes changes(const KCalendarCore::Attendee::List &before, const KCalendarCore::Attendee::List &after)
{
    Changes found;
    for (const KCalendarCore::Attendee &attendee : after) {
        if (!contains(before, attendee.email())) {
            found.added.append(attendee);
        }
    }
    for (const KCalendarCore::Attendee &attendee : before) {
        if (!contains(after, attendee.email())) {
            found.removed.append(attendee);
        }
    }
    return found;
}

bool organizedByYou(const KCalendarCore::Incidence::Ptr &incidence, const QStringList &emails)
{
    if (!incidence) {
        return false;
    }
    const QString organizer = incidence->organizer().email();
    return organizer.isEmpty() || isYours(organizer, emails);
}

KCalendarCore::Person organizerFor(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Person::List &identities)
{
    KCalendarCore::Person organizer = incidence ? incidence->organizer() : KCalendarCore::Person();
    if (organizer.email().isEmpty()) {
        return identities.value(0);
    }
    if (organizer.name().isEmpty()) {
        for (const KCalendarCore::Person &identity : identities) {
            if (identity.email().compare(organizer.email(), Qt::CaseInsensitive) == 0) {
                organizer.setName(identity.name());
                break;
            }
        }
    }
    return organizer;
}

Delivery deliveryFor(const QString &resource)
{
    if (resource.startsWith("akonadi_davgroupware_resource"_L1)) {
        return Delivery::Server;
    }
    if (resource.startsWith("akonadi_ical_resource"_L1) || resource.startsWith("akonadi_icaldir_resource"_L1)) {
        return Delivery::ThisComputer;
    }
    return Delivery::Account;
}

Question askBeforeSaving(const Changes &changes, Delivery delivery)
{
    QStringList added;
    for (const KCalendarCore::Attendee &attendee : changes.added) {
        added.append(who(attendee));
    }
    QStringList removed;
    for (const KCalendarCore::Attendee &attendee : changes.removed) {
        removed.append(who(attendee));
    }
    const QLocale locale;
    Question question;
    if (delivery == Delivery::ThisComputer) {
        question.text = i18nc("@info %1 is a list of people", "Save without telling %1?", locale.createSeparatedList(added + removed));
        question.detail = i18nc("@info", "This calendar is only on this computer, so there is no server to send the invitation, and they will not be told.");
        question.confirm = i18nc("@action:button", "Save");
        question.decline = i18nc("@action:button go back to the event", "Cancel");
        return question;
    }
    if (removed.isEmpty()) {
        question.text = i18nc("@info %1 is a list of people", "Send the invitation to %1?", locale.createSeparatedList(added));
    } else if (added.isEmpty()) {
        question.text = i18nc("@info %1 is a list of people", "Tell %1 they are no longer invited?", locale.createSeparatedList(removed));
    } else {
        question.text = i18nc("@info %1 and %2 are lists of people",
                              "Send the invitation to %1, and tell %2 they are no longer invited?",
                              locale.createSeparatedList(added),
                              locale.createSeparatedList(removed));
    }
    if (delivery == Delivery::Server) {
        question.detail = i18nc("@info",
                                "Your calendar server tells them when the event syncs; while you are offline, the change waits on this computer. "
                                "Choose Don't Send to go back to the event.");
        question.confirm = i18nc("@action:button", "Send");
        question.decline = i18nc("@action:button", "Don't Send");
    } else {
        question.detail = i18nc("@info",
                                "This calendar's account decides whether they are told when the event syncs. No email is sent from this computer. "
                                "Choose Cancel to go back to the event.");
        question.confirm = i18nc("@action:button", "Save");
        question.decline = i18nc("@action:button go back to the event", "Cancel");
    }
    return question;
}
} // namespace KMail::Invitations
