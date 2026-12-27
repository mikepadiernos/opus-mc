/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/eventtiming.h"
#include "../calendar/recurrenceedit.h"

#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
QDateTime at(QDate day, int hour, int minute = 0)
{
    return QDateTime(day, QTime(hour, minute), QTimeZone::systemTimeZone());
}
}

class EventTimingTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void snapsToQuarterHours()
    {
        QCOMPARE(EventTiming::snapped(9.1), 9.0);
        QCOMPARE(EventTiming::snapped(9.13), 9.25);
        QCOMPARE(EventTiming::snapped(-1), 0.0);
        QCOMPARE(EventTiming::snapped(25), 24.0);
        const QDate day(2026, 12, 23);
        QCOMPARE(EventTiming::timeAt(day, 14.4), at(day, 14, 30));
        QCOMPARE(EventTiming::timeAt(day, 24), at(day.addDays(1), 0));
    }

    void movesAndResizesAnEvent()
    {
        const QDate day(2026, 12, 23);
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        event->setSummary(u"Review"_s);
        event->setDtStart(at(day, 9));
        event->setDtEnd(at(day, 10));
        const auto moved = EventTiming::retimed(event, at(day, 9), at(day.addDays(1), 13, 15), at(day.addDays(1), 14, 15));
        QCOMPARE(moved->dtStart(), at(day.addDays(1), 13, 15));
        QCOMPARE(moved->dtEnd(), at(day.addDays(1), 14, 15));
        QCOMPARE(event->dtStart(), at(day, 9));
        const auto longer = EventTiming::retimed(event, at(day, 9), at(day, 9), at(day, 11, 30));
        QCOMPARE(longer->dtEnd(), at(day, 11, 30));
    }

    void movesAWholeSeriesOrOneOccurrence()
    {
        const QDate first(2026, 12, 21);
        KCalendarCore::Event::Ptr series(new KCalendarCore::Event);
        series->setSummary(u"Standup"_s);
        series->setDtStart(at(first, 9));
        series->setDtEnd(at(first, 9, 15));
        series->recurrence()->setDaily(1);
        // Moving Wednesday's occurrence an hour later moves every one.
        const QDate wednesday = first.addDays(2);
        const auto all = EventTiming::retimed(series, at(wednesday, 9), at(wednesday, 10), at(wednesday, 10, 30));
        QCOMPARE(all->dtStart(), at(first, 10));
        QCOMPARE(all->dtEnd(), at(first, 10, 30));
        QVERIFY(all->recurs());
        // Only Wednesday's: an exception at the new time.
        const auto exception = RecurrenceEdit::occurrenceException(series, at(wednesday, 9));
        const auto one = EventTiming::retimed(exception, exception->dtStart(), at(wednesday, 11), at(wednesday, 11, 15));
        QCOMPARE(one->dtStart(), at(wednesday, 11));
        QCOMPARE(one->recurrenceId(), at(wednesday, 9));
        QVERIFY(!one->recurs());
    }
};

QTEST_GUILESS_MAIN(EventTimingTest)
#include "eventtimingtest.moc"
