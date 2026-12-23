/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/recurrenceedit.h"

#include <KCalendarCore/MemoryCalendar>
#include <KCalendarCore/OccurrenceIterator>

#include <QTest>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;
namespace RecurrenceEdit = KMail::RecurrenceEdit;

class RecurrenceEditTest : public QObject
{
    Q_OBJECT

    static QDateTime at(QDate date, int hour)
    {
        return QDateTime(date, QTime(hour, 0), QTimeZone::systemTimeZone());
    }

    static KCalendarCore::Event::Ptr standup()
    {
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        event->setSummary(u"Standup"_s);
        event->setDtStart(at(QDate(2026, 12, 21), 9));
        event->setDtEnd(at(QDate(2026, 12, 21), 10));
        event->recurrence()->setDaily(1);
        event->recurrence()->setDuration(5);
        return event;
    }

    /** The occurrences' starts in December 2026, as a calendar lists them. */
    static QList<QDateTime> starts(const KCalendarCore::Calendar &calendar)
    {
        QList<QDateTime> found;
        KCalendarCore::OccurrenceIterator it(calendar, at(QDate(2026, 12, 1), 0), at(QDate(2027, 1, 1), 0));
        while (it.hasNext()) {
            it.next();
            found.append(it.occurrenceStartDate().toTimeZone(QTimeZone::systemTimeZone()));
        }
        std::sort(found.begin(), found.end());
        return found;
    }

private Q_SLOTS:
    void leavesOutOneOccurrence()
    {
        const auto series = standup();
        const auto changed = RecurrenceEdit::withoutOccurrence(series, at(QDate(2026, 12, 23), 9));
        QVERIFY(changed);
        QVERIFY(changed != series);
        // The original is left as it was.
        QVERIFY(series->recurrence()->exDateTimes().isEmpty());

        KCalendarCore::MemoryCalendar calendar(QTimeZone::systemTimeZone());
        calendar.addEvent(changed);
        QCOMPARE(starts(calendar),
                 (QList<QDateTime>{at(QDate(2026, 12, 21), 9), at(QDate(2026, 12, 22), 9), at(QDate(2026, 12, 24), 9), at(QDate(2026, 12, 25), 9)}));
    }

    void leavesOutOneAllDayOccurrence()
    {
        KCalendarCore::Event::Ptr series(new KCalendarCore::Event);
        series->setSummary(u"Holiday"_s);
        series->setDtStart(QDate(2026, 12, 21).startOfDay());
        series->setDtEnd(QDate(2026, 12, 21).startOfDay());
        series->setAllDay(true);
        series->recurrence()->setWeekly(1);
        series->recurrence()->setDuration(3);
        const auto changed = RecurrenceEdit::withoutOccurrence(series, QDate(2026, 12, 28).startOfDay());
        QCOMPARE(changed->recurrence()->exDates(), KCalendarCore::DateList{QDate(2026, 12, 28)});
        QVERIFY(!changed->recursOn(QDate(2026, 12, 28), QTimeZone::systemTimeZone()));
        QVERIFY(changed->recursOn(QDate(2027, 1, 4), QTimeZone::systemTimeZone()));
    }

    void replacesOneOccurrenceWithAnException()
    {
        const auto series = standup();
        const auto exception = RecurrenceEdit::occurrenceException(series, at(QDate(2026, 12, 22), 9));
        QVERIFY(exception);
        QCOMPARE(exception->uid(), series->uid());
        QCOMPARE(exception->recurrenceId(), at(QDate(2026, 12, 22), 9));
        QVERIFY(!exception->recurs());
        QCOMPARE(exception->dtStart(), at(QDate(2026, 12, 22), 9));
        QCOMPARE(exception->dtEnd(), at(QDate(2026, 12, 22), 10));
        QCOMPARE(exception->summary(), u"Standup"_s);

        // Moved to 11:00 that day only.
        exception->setDtStart(at(QDate(2026, 12, 22), 11));
        exception->setDtEnd(at(QDate(2026, 12, 22), 12));
        KCalendarCore::MemoryCalendar calendar(QTimeZone::systemTimeZone());
        calendar.addEvent(series);
        calendar.addEvent(exception);
        QCOMPARE(starts(calendar),
                 (QList<QDateTime>{at(QDate(2026, 12, 21), 9),
                                   at(QDate(2026, 12, 22), 11),
                                   at(QDate(2026, 12, 23), 9),
                                   at(QDate(2026, 12, 24), 9),
                                   at(QDate(2026, 12, 25), 9)}));
    }
};

QTEST_GUILESS_MAIN(RecurrenceEditTest)

#include "recurrenceedittest.moc"
