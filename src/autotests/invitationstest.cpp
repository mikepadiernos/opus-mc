/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Invitations in Calendar (#578, #454): your answer, answering, the count of
// events waiting for it, and asking before inviting people.

#include "../calendar/invitations.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/MemoryCalendar>
#include <KCalendarCore/Recurrence>

#include <QLocale>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
namespace Invitations = KMail::Invitations;
using KCalendarCore::Attendee;

namespace
{
const QStringList yours{u"Me@Example.org"_s, u"me@work.example"_s};
const QDate today(2026, 12, 22);

QDateTime at(int days, int hour)
{
    return QDateTime(today.addDays(days), QTime(hour, 0), QTimeZone::systemTimeZone());
}

KCalendarCore::Event::Ptr
meeting(const QString &summary, int days, Attendee::PartStat status = Attendee::NeedsAction, const QString &email = u"me@example.org"_s)
{
    KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
    event->setSummary(summary);
    event->setDtStart(at(days, 10));
    event->setDtEnd(at(days, 11));
    event->setOrganizer(KCalendarCore::Person(u"Ada Lovelace"_s, u"ada@example.org"_s));
    event->addAttendee(Attendee(u"Ada Lovelace"_s, u"ada@example.org"_s, false, Attendee::Accepted));
    event->addAttendee(Attendee(u"Me"_s, email, true, status));
    return event;
}
}

class InvitationsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void findsYourAnswer()
    {
        const auto event = meeting(u"Review"_s, 1);
        const Attendee you = Invitations::yourAttendance(event, yours);
        QVERIFY(!you.isNull());
        QCOMPARE(you.status(), Attendee::NeedsAction);
        QVERIFY(Invitations::awaitsYourAnswer(event, yours));
        QVERIFY(!Invitations::awaitsYourAnswer(event, {u"other@example.org"_s}));
        QVERIFY(Invitations::yourAttendance(event, {}).isNull());

        // Your own event is not an invitation to you.
        event->setOrganizer(KCalendarCore::Person(u"Me"_s, u"ME@example.org"_s));
        QVERIFY(Invitations::yourAttendance(event, yours).isNull());
        QVERIFY(!Invitations::awaitsYourAnswer(event, yours));

        const auto cancelled = meeting(u"Cancelled"_s, 1);
        cancelled->setStatus(KCalendarCore::Incidence::StatusCanceled);
        QVERIFY(!Invitations::awaitsYourAnswer(cancelled, yours));
        QVERIFY(!Invitations::awaitsYourAnswer(nullptr, yours));
    }

    void answersOnlyYourOwn()
    {
        const auto event = meeting(u"Review"_s, 1);
        QVERIFY(Invitations::answer(event, yours, Attendee::Accepted));
        const Attendee you = Invitations::yourAttendance(event, yours);
        QCOMPARE(you.status(), Attendee::Accepted);
        QVERIFY(!you.RSVP());
        QVERIFY(!Invitations::awaitsYourAnswer(event, yours));
        // The organizer's answer is left alone.
        QCOMPARE(event->attendees().constFirst().status(), Attendee::Accepted);
        QVERIFY(Invitations::answer(event, yours, Attendee::Declined));
        QCOMPARE(Invitations::yourAttendance(event, yours).status(), Attendee::Declined);

        const auto other = meeting(u"Not mine"_s, 1, Attendee::NeedsAction, u"someone@example.org"_s);
        QVERIFY(!Invitations::answer(other, yours, Attendee::Accepted));
        QCOMPARE(other->attendees().constLast().status(), Attendee::NeedsAction);
    }

    void countsEventsWaitingForAnAnswer()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        calendar->addEvent(meeting(u"Tomorrow"_s, 1));
        calendar->addEvent(meeting(u"Answered"_s, 2, Attendee::Accepted));
        calendar->addEvent(meeting(u"Yesterday"_s, -1));
        calendar->addEvent(meeting(u"Far away"_s, 100));
        calendar->addEvent(meeting(u"Someone else's"_s, 3, Attendee::NeedsAction, u"other@example.org"_s));
        // A weekly series that began earlier counts once.
        auto weekly = meeting(u"Weekly"_s, -14);
        weekly->recurrence()->setWeekly(1);
        calendar->addEvent(weekly);
        QCOMPARE(Invitations::awaitingCount(calendar, yours, today, 60), 2);
        QCOMPARE(Invitations::awaitingCount(calendar, yours, today, 120), 3);
        QCOMPARE(Invitations::awaitingCount(calendar, {}, today, 60), 0);
        QCOMPARE(Invitations::awaitingCount(nullptr, yours, today, 60), 0);
    }

    void describesAttendees()
    {
        const auto event = meeting(u"Review"_s, 1, Attendee::Tentative);
        QCOMPARE(Invitations::attendeeLines(event), (QStringList{u"Ada Lovelace (Accepted)"_s, u"Me (Maybe)"_s}));
        QCOMPARE(Invitations::answerName(Attendee::NeedsAction), u"Not answered yet"_s);
        KCalendarCore::Event::Ptr alone(new KCalendarCore::Event);
        QVERIFY(Invitations::attendeeLines(alone).isEmpty());
    }

    void listsWhoIsInvitedAndWhoIsNot()
    {
        const auto before = meeting(u"Review"_s, 1);
        KCalendarCore::Event::Ptr after(before->clone());
        after->setAttendees({Attendee(u"Ada Lovelace"_s, u"ADA@example.org"_s, false, Attendee::Accepted),
                             Attendee(u"Grace Hopper"_s, u"grace@example.org"_s, true, Attendee::NeedsAction)});
        const Invitations::Changes changes = Invitations::changes(before, after);
        // An address in other letters is the same person.
        QCOMPARE(changes.added.size(), 1);
        QCOMPARE(changes.added.constFirst().email(), u"grace@example.org"_s);
        QCOMPARE(changes.removed.size(), 1);
        QCOMPARE(changes.removed.constFirst().name(), u"Me"_s);
        QVERIFY(Invitations::changes(before, before).isEmpty());
        // Everyone a new event invites is added.
        QCOMPARE(Invitations::changes(nullptr, after).added.size(), 2);
        QVERIFY(Invitations::changes(nullptr, nullptr).isEmpty());
    }

    void findsTheOrganizer()
    {
        const KCalendarCore::Person::List identities{KCalendarCore::Person(u"Mike"_s, u"me@example.org"_s),
                                                     KCalendarCore::Person(u"Mike at Work"_s, u"me@work.example"_s)};
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        // A new event is yours, organized by your default identity.
        QVERIFY(Invitations::organizedByYou(event, yours));
        QCOMPARE(Invitations::organizerFor(event, identities), identities.constFirst());
        QVERIFY(Invitations::organizerFor(event, {}).isEmpty());
        // Your identity with the organizer's address names it.
        event->setOrganizer(KCalendarCore::Person(QString(), u"ME@work.example"_s));
        QVERIFY(Invitations::organizedByYou(event, yours));
        QCOMPARE(Invitations::organizerFor(event, identities).name(), u"Mike at Work"_s);
        QCOMPARE(Invitations::organizerFor(event, identities).email(), u"ME@work.example"_s);
        // Someone else's event stays theirs.
        const auto theirs = meeting(u"Review"_s, 1);
        QVERIFY(!Invitations::organizedByYou(theirs, yours));
        QCOMPARE(Invitations::organizerFor(theirs, identities).email(), u"ada@example.org"_s);
        QVERIFY(!Invitations::organizedByYou(nullptr, yours));
    }

    void knowsWhoSendsInvitations()
    {
        QCOMPARE(Invitations::deliveryFor(u"akonadi_davgroupware_resource_0"_s), Invitations::Delivery::Server);
        QCOMPARE(Invitations::deliveryFor(u"akonadi_ical_resource_2"_s), Invitations::Delivery::ThisComputer);
        QCOMPARE(Invitations::deliveryFor(u"akonadi_icaldir_resource_0"_s), Invitations::Delivery::ThisComputer);
        QCOMPARE(Invitations::deliveryFor(u"akonadi_google_resource_0"_s), Invitations::Delivery::Account);
        QCOMPARE(Invitations::deliveryFor(QString()), Invitations::Delivery::Account);
    }

    void asksNamingWhoWillBeTold()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
        const Attendee ada(u"Ada Lovelace"_s, u"ada@example.org"_s);
        const Attendee grace(QString(), u"grace@example.org"_s);
        const Attendee alan(u"Alan"_s, u"alan@example.org"_s);

        Invitations::Question question = Invitations::askBeforeSaving({{ada, grace}, {}}, Invitations::Delivery::Server);
        QCOMPARE(question.text, u"Send the invitation to Ada Lovelace and grace@example.org?"_s);
        QVERIFY(question.detail.contains(u"server"_s));
        QCOMPARE(question.confirm, u"Send"_s);
        QCOMPARE(question.decline, u"Don't Send"_s);

        question = Invitations::askBeforeSaving({{}, {alan}}, Invitations::Delivery::Server);
        QCOMPARE(question.text, u"Tell Alan they are no longer invited?"_s);
        question = Invitations::askBeforeSaving({{ada}, {alan}}, Invitations::Delivery::Server);
        QCOMPARE(question.text, u"Send the invitation to Ada Lovelace, and tell Alan they are no longer invited?"_s);

        // A calendar only on this computer tells no one, and says so.
        question = Invitations::askBeforeSaving({{ada}, {alan}}, Invitations::Delivery::ThisComputer);
        QCOMPARE(question.text, u"Save without telling Ada Lovelace and Alan?"_s);
        QVERIFY(question.detail.contains(u"only on this computer"_s));
        QVERIFY(question.detail.contains(u"will not be told"_s));
        QCOMPARE(question.confirm, u"Save"_s);

        question = Invitations::askBeforeSaving({{ada}, {}}, Invitations::Delivery::Account);
        QCOMPARE(question.text, u"Send the invitation to Ada Lovelace?"_s);
        QVERIFY(question.detail.contains(u"No email is sent from this computer"_s));
        QCOMPARE(question.confirm, u"Save"_s);
    }
};

QTEST_MAIN(InvitationsTest)
#include "invitationstest.moc"
