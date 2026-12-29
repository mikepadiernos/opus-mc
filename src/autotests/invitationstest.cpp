/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Invitations in Calendar (#578): your answer, answering, and the count of
// events waiting for it.

#include "../calendar/invitations.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/MemoryCalendar>
#include <KCalendarCore/Recurrence>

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
};

QTEST_MAIN(InvitationsTest)
#include "invitationstest.moc"
