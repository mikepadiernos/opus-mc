/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/eventreminders.h"

#include <KCalendarCore/Alarm>
#include <KCalendarCore/Event>
#include <KCalendarCore/Todo>

#include <QLocale>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
namespace EventReminders = KMail::EventReminders;

class EventRemindersTest : public QObject
{
    Q_OBJECT

    static KCalendarCore::Event::Ptr event()
    {
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        event->setSummary(u"Review"_s);
        event->setDtStart(QDateTime(QDate(2026, 12, 23), QTime(10, 0), QTimeZone::systemTimeZone()));
        event->setDtEnd(QDateTime(QDate(2026, 12, 23), QTime(11, 0), QTimeZone::systemTimeZone()));
        return event;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

    void offersChoices()
    {
        const QList<EventReminders::Choice> timed = EventReminders::choices(false);
        QCOMPARE(timed.constFirst().offset, EventReminders::none);
        QCOMPARE(timed.constFirst().label, u"None"_s);
        QCOMPARE(timed.at(1).label, u"At the start"_s);
        QCOMPARE(timed.at(4).label, u"15 minutes before"_s);
        QCOMPARE(timed.at(6).label, u"1 hour before"_s);
        QCOMPARE(timed.constLast().label, u"7 days before"_s);

        const QList<EventReminders::Choice> allDay = EventReminders::choices(true);
        QCOMPARE(allDay.size(), 5);
        QCOMPARE(allDay.at(1).label, u"On the day at 09:00"_s);
        QCOMPARE(allDay.at(2).offset, -15 * 60);
        QCOMPARE(allDay.at(2).label, u"The day before at 09:00"_s);
        QCOMPARE(allDay.at(3).label, u"2 days before at 09:00"_s);
    }

    void describesOtherTimes()
    {
        QCOMPARE(EventReminders::describe(-90, false), u"1 hour 30 minutes before"_s);
        QCOMPARE(EventReminders::describe(-1, false), u"1 minute before"_s);
        QCOMPARE(EventReminders::describe(20, false), u"20 minutes after the start"_s);
        QCOMPARE(EventReminders::describe(-(24 * 60) + 17 * 60 + 30, true), u"The day before at 17:30"_s);
        QCOMPARE(EventReminders::describe(EventReminders::none, true), u"None"_s);
    }

    void setsAndReadsAReminder()
    {
        const auto review = event();
        QCOMPARE(EventReminders::offsetOf(review).value_or(1), EventReminders::none);

        EventReminders::setOffset(review, -15);
        QCOMPARE(review->alarms().size(), 1);
        const KCalendarCore::Alarm::Ptr alarm = review->alarms().constFirst();
        QCOMPARE(alarm->type(), KCalendarCore::Alarm::Display);
        QVERIFY(alarm->enabled());
        QCOMPARE(alarm->time(), QDateTime(QDate(2026, 12, 23), QTime(9, 45), QTimeZone::systemTimeZone()));
        QCOMPARE(EventReminders::offsetOf(review).value_or(1), -15);

        // A new choice replaces it.
        EventReminders::setOffset(review, -60);
        QCOMPARE(review->alarms().size(), 1);
        QCOMPARE(EventReminders::offsetOf(review).value_or(1), -60);
        EventReminders::setOffset(review, EventReminders::none);
        QVERIFY(review->alarms().isEmpty());
    }

    void reportsRemindersItCannotShow()
    {
        const auto review = event();
        EventReminders::setOffset(review, -15);
        KCalendarCore::Alarm::Ptr second = review->newAlarm();
        second->setStartOffset(KCalendarCore::Duration(-3600));
        QVERIFY(!EventReminders::offsetOf(review).has_value());

        const auto fixed = event();
        KCalendarCore::Alarm::Ptr atTime = fixed->newAlarm();
        atTime->setTime(QDateTime(QDate(2026, 12, 22), QTime(18, 0), QTimeZone::systemTimeZone()));
        QVERIFY(!EventReminders::offsetOf(fixed).has_value());
    }

    void setsAndReadsSeveralReminders()
    {
        const auto review = event();
        EventReminders::setOffsets(review, {-15, -24 * 60, EventReminders::none, -15});
        QCOMPARE(review->alarms().size(), 2);
        QCOMPARE(EventReminders::offsetsOf(review).value_or(QList<int>{}), (QList<int>{-24 * 60, -15}));
        // One reminder is still one offset; several are not.
        QVERIFY(!EventReminders::offsetOf(review).has_value());
        EventReminders::setOffsets(review, {});
        QVERIFY(review->alarms().isEmpty());
        QVERIFY(EventReminders::offsetsOf(review).value_or(QList<int>{1}).isEmpty());
    }

    void remindsOfTasksFromTheirDueDate()
    {
        KCalendarCore::Todo::Ptr task(new KCalendarCore::Todo);
        task->setSummary(u"Report"_s);
        task->setDtDue(QDate(2026, 12, 24).startOfDay(), true);
        task->setAllDay(true);
        EventReminders::setOffset(task, 9 * 60 - 24 * 60);
        QCOMPARE(task->alarms().size(), 1);
        QVERIFY(task->alarms().constFirst()->hasEndOffset());
        QCOMPARE(task->alarms().constFirst()->time().date(), QDate(2026, 12, 23));
        QCOMPARE(task->alarms().constFirst()->time().time(), QTime(9, 0));
        QCOMPARE(EventReminders::offsetOf(task).value_or(1), 9 * 60 - 24 * 60);
        // A reminder from the start of a task is not one the dialog shows.
        KCalendarCore::Todo::Ptr started(task->clone());
        started->clearAlarms();
        started->newAlarm()->setStartOffset(KCalendarCore::Duration(0));
        QVERIFY(!EventReminders::offsetOf(started).has_value());
    }
};

QTEST_GUILESS_MAIN(EventRemindersTest)

#include "eventreminderstest.moc"
