/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/yearview.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/MemoryCalendar>

#include <QCalendarWidget>
#include <QSignalSpy>
#include <QTest>
#include <QTextCharFormat>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::YearView;

class YearViewTest : public QObject
{
    Q_OBJECT

    static KCalendarCore::Event::Ptr event(const QString &summary, const QDateTime &start, const QDateTime &end, bool allDay = false)
    {
        auto created = KCalendarCore::Event::Ptr(new KCalendarCore::Event);
        created->setSummary(summary);
        created->setDtStart(start);
        created->setDtEnd(end);
        created->setAllDay(allDay);
        return created;
    }

    static QDateTime at(QDate date, int hour)
    {
        return QDateTime(date, QTime(hour, 0), QTimeZone::systemTimeZone());
    }

    KCalendarCore::MemoryCalendar::Ptr mCalendar;

private Q_SLOTS:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
        mCalendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        mCalendar->addEvent(event(u"Standup"_s, at(QDate(2026, 3, 10), 9), at(QDate(2026, 3, 10), 10)));
        mCalendar->addEvent(event(u"Review"_s, at(QDate(2026, 3, 10), 14), at(QDate(2026, 3, 10), 15)));
        // An all-day trip across a month end, and one from the year before into this one.
        mCalendar->addEvent(event(u"Trip"_s, QDateTime(QDate(2026, 4, 29), {}), QDateTime(QDate(2026, 5, 2), {}), true));
        mCalendar->addEvent(event(u"New Year"_s, QDateTime(QDate(2025, 12, 31), {}), QDateTime(QDate(2026, 1, 1), {}), true));
        auto weekly = event(u"Weekly"_s, at(QDate(2026, 12, 7), 11), at(QDate(2026, 12, 7), 12));
        weekly->recurrence()->setWeekly(1);
        mCalendar->addEvent(weekly);
    }

    void countsEventsPerDay()
    {
        const QHash<QDate, int> counts = YearView::eventCounts(mCalendar, 2026);
        QCOMPARE(counts.value(QDate(2026, 3, 10)), 2);
        QCOMPARE(counts.value(QDate(2026, 3, 11)), 0);
        QCOMPARE(counts.value(QDate(2026, 4, 30)), 1);
        QCOMPARE(counts.value(QDate(2026, 5, 2)), 1);
        QCOMPARE(counts.value(QDate(2026, 1, 1)), 1);
        // A repeating event counts on each day it happens this year, not the next.
        QCOMPARE(counts.value(QDate(2026, 12, 14)), 1);
        QCOMPARE(counts.value(QDate(2026, 12, 28)), 1);
        QVERIFY(!counts.contains(QDate(2027, 1, 4)));
        QCOMPARE(YearView::eventCounts(mCalendar, 2027).value(QDate(2027, 1, 4)), 1);
    }

    void marksDaysAndReportsChoices()
    {
        YearView view(mCalendar);
        view.setToday(QDate(2026, 3, 10));
        view.setYear(2026);
        QCOMPARE(view.eventCount(QDate(2026, 3, 10)), 2);
        QCalendarWidget *march = view.monthCalendar(3);
        QCOMPARE(march->minimumDate(), QDate(2026, 3, 1));
        QCOMPARE(march->maximumDate(), QDate(2026, 3, 31));
        QCOMPARE(march->selectedDate(), QDate(2026, 3, 10));
        // Bold and underlined, with the count in the tooltip.
        const QTextCharFormat busy = march->dateTextFormat(QDate(2026, 3, 10));
        QCOMPARE(busy.fontWeight(), int(QFont::Bold));
        QVERIFY(busy.fontUnderline());
        QVERIFY(busy.toolTip().contains(u"2 events"_s));
        QVERIFY(!march->dateTextFormat(QDate(2026, 3, 11)).fontUnderline());

        QSignalSpy chosen(&view, &YearView::dateChosen);
        Q_EMIT march->activated(QDate(2026, 3, 10));
        QCOMPARE(chosen.count(), 1);
        QCOMPARE(chosen.constFirst().at(0).toDate(), QDate(2026, 3, 10));
        // Selecting from the workspace does not report a choice.
        view.selectDate(QDate(2026, 7, 4));
        QCOMPARE(chosen.count(), 1);
        QCOMPARE(view.monthCalendar(7)->selectedDate(), QDate(2026, 7, 4));

        view.setFirstDayOfWeek(Qt::Sunday);
        QCOMPARE(march->firstDayOfWeek(), Qt::Sunday);

        // Another year, and changes in the calendar.
        view.selectDate(QDate(2027, 1, 4));
        QCOMPARE(view.year(), 2027);
        QCOMPARE(view.eventCount(QDate(2027, 1, 4)), 1);
        QCOMPARE(view.monthCalendar(1)->minimumDate(), QDate(2027, 1, 1));
        auto party = event(u"Party"_s, at(QDate(2027, 2, 14), 20), at(QDate(2027, 2, 14), 23));
        mCalendar->addEvent(party);
        QTRY_COMPARE(view.eventCount(QDate(2027, 2, 14)), 1);
        mCalendar->deleteEvent(party);
        QTRY_COMPARE(view.eventCount(QDate(2027, 2, 14)), 0);
    }
};

QTEST_MAIN(YearViewTest)

#include "yearviewtest.moc"
