/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/monthmodel.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/MemoryCalendar>

#include <QAbstractItemModelTester>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::MonthModel;

class MonthModelTest : public QObject
{
    Q_OBJECT
private:
    static KCalendarCore::Event::Ptr event(const QString &summary, const QDateTime &start, const QDateTime &end)
    {
        auto event = KCalendarCore::Event::Ptr(new KCalendarCore::Event);
        event->setSummary(summary);
        event->setDtStart(start);
        event->setDtEnd(end);
        return event;
    }

    static QDateTime at(QDate date, int hour)
    {
        return QDateTime(date, QTime(hour, 0), QTimeZone::systemTimeZone());
    }

    static QStringList lines(const MonthModel &model, QDate date)
    {
        return model.indexOf(date).data(MonthModel::EventLinesRole).toStringList();
    }

private Q_SLOTS:
    void initTestCase()
    {
        // Weeks start on Monday and times read 09:00.
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

    void gridStartsOnTheFirstDayOfTheWeek()
    {
        // December 2026 starts on a Tuesday.
        QCOMPARE(MonthModel::gridStart(QDate(2026, 12, 15), Qt::Monday), QDate(2026, 11, 30));
        QCOMPARE(MonthModel::gridStart(QDate(2026, 12, 15), Qt::Sunday), QDate(2026, 11, 29));
        // A month that starts on the first day of the week begins with it.
        QCOMPARE(MonthModel::gridStart(QDate(2027, 2, 10), Qt::Monday), QDate(2027, 2, 1));
    }

    void listsEventsOnTheirDays()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto standup = event(u"Standup"_s, at(QDate(2026, 12, 21), 9), at(QDate(2026, 12, 21), 10));
        standup->recurrence()->setDaily(1);
        standup->recurrence()->setDuration(3);
        calendar->addEvent(standup);
        auto trip = KCalendarCore::Event::Ptr(new KCalendarCore::Event);
        trip->setSummary(u"Trip"_s);
        trip->setDtStart(QDate(2026, 12, 22).startOfDay());
        trip->setDtEnd(QDate(2026, 12, 24).startOfDay());
        trip->setAllDay(true);
        calendar->addEvent(trip);
        calendar->addEvent(event(u"Party"_s, at(QDate(2026, 12, 31), 20), at(QDate(2027, 1, 1), 2)));
        calendar->addEvent(event(u"Far"_s, at(QDate(2027, 3, 1), 9), at(QDate(2027, 3, 1), 10)));

        MonthModel model(calendar);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setToday(QDate(2026, 12, 22));
        model.setMonth(QDate(2026, 12, 1));
        QCOMPARE(model.rowCount(), 6);
        QCOMPARE(model.columnCount(), 7);
        QCOMPARE(model.index(0, 0).data(MonthModel::DateRole).toDate(), QDate(2026, 11, 30));
        QVERIFY(!model.index(0, 0).data(MonthModel::InMonthRole).toBool());
        QVERIFY(model.indexOf(QDate(2026, 12, 22)).data(MonthModel::IsTodayRole).toBool());
        QCOMPARE(model.headerData(0, Qt::Horizontal).toString(), u"Mon"_s);

        QCOMPARE(lines(model, QDate(2026, 12, 21)), QStringList{u"09:00 Standup"_s});
        // All-day events come first.
        QCOMPARE(lines(model, QDate(2026, 12, 22)), (QStringList{u"Trip"_s, u"09:00 Standup"_s}));
        QCOMPARE(lines(model, QDate(2026, 12, 23)), (QStringList{u"Trip"_s, u"09:00 Standup"_s}));
        QCOMPARE(lines(model, QDate(2026, 12, 24)), QStringList{u"Trip"_s});
        QVERIFY(lines(model, QDate(2026, 12, 25)).isEmpty());
        // An event past midnight shows its time on its first day only.
        QCOMPARE(lines(model, QDate(2026, 12, 31)), QStringList{u"20:00 Party"_s});
        QCOMPARE(lines(model, QDate(2027, 1, 1)), QStringList{u"Party"_s});
        QCOMPARE(model.eventsOn(QDate(2026, 12, 22)).size(), 2);
        // A repeating event's occurrence carries that day's times.
        const QList<MonthModel::Occurrence> occurrences = model.occurrencesOn(QDate(2026, 12, 23));
        QCOMPARE(occurrences.size(), 2);
        QVERIFY(occurrences.at(0).allDay);
        QCOMPARE(occurrences.at(1).incidence->summary(), u"Standup"_s);
        QCOMPARE(occurrences.at(1).start, at(QDate(2026, 12, 23), 9));
        QCOMPARE(occurrences.at(1).end, at(QDate(2026, 12, 23), 10));
        QVERIFY(!model.indexOf(QDate(2027, 3, 1)).isValid());

        model.setMonth(QDate(2027, 3, 15));
        QCOMPARE(lines(model, QDate(2027, 3, 1)), QStringList{u"09:00 Far"_s});
    }

    void followsCalendarChanges()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        MonthModel model(calendar);
        model.setMonth(QDate(2026, 12, 1));
        auto added = event(u"Added"_s, at(QDate(2026, 12, 10), 14), at(QDate(2026, 12, 10), 15));
        calendar->addEvent(added);
        QTRY_COMPARE(lines(model, QDate(2026, 12, 10)), QStringList{u"14:00 Added"_s});
        calendar->deleteEvent(added);
        QTRY_VERIFY(lines(model, QDate(2026, 12, 10)).isEmpty());
    }

    void showsAWeek()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        calendar->addEvent(event(u"Party"_s, at(QDate(2026, 12, 31), 20), at(QDate(2027, 1, 1), 2)));
        calendar->addEvent(event(u"Before"_s, at(QDate(2026, 12, 27), 9), at(QDate(2026, 12, 27), 10)));

        MonthModel model(calendar);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setToday(QDate(2026, 12, 22));
        model.setMonth(QDate(2026, 12, 31));
        model.setSpan(MonthModel::Span::Week);
        QCOMPARE(model.span(), MonthModel::Span::Week);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.columnCount(), 7);
        QCOMPARE(model.firstDay(), QDate(2026, 12, 28));
        QCOMPARE(model.lastDay(), QDate(2027, 1, 3));
        QCOMPARE(model.index(0, 0).data(MonthModel::DateRole).toDate(), QDate(2026, 12, 28));
        // Every day of the week is its own, across the turn of the month.
        QVERIFY(model.indexOf(QDate(2027, 1, 3)).data(MonthModel::InMonthRole).toBool());
        QVERIFY(!model.indexOf(QDate(2026, 12, 27)).isValid());
        QCOMPARE(lines(model, QDate(2026, 12, 31)), QStringList{u"20:00 Party"_s});
        QCOMPARE(lines(model, QDate(2027, 1, 1)), QStringList{u"Party"_s});

        // A week earlier.
        model.setMonth(QDate(2026, 12, 24));
        QCOMPARE(model.firstDay(), QDate(2026, 12, 21));
        QCOMPARE(lines(model, QDate(2026, 12, 27)), QStringList{u"09:00 Before"_s});
        QVERIFY(model.indexOf(QDate(2026, 12, 22)).data(MonthModel::IsTodayRole).toBool());

        model.setSpan(MonthModel::Span::Month);
        QCOMPARE(model.rowCount(), MonthModel::weeks);
        QCOMPARE(model.firstDay(), QDate(2026, 11, 30));
        QCOMPARE(MonthModel::weekStart(QDate(2026, 12, 20), Qt::Sunday), QDate(2026, 12, 20));
        QCOMPARE(MonthModel::weekStart(QDate(2026, 12, 20), Qt::Monday), QDate(2026, 12, 14));
    }
    void startsWeeksOnTheChosenDay()
    {
        MonthModel model(nullptr);
        QAbstractItemModelTester tester(&model);
        model.setToday(QDate(2026, 12, 23));
        model.setMonth(QDate(2026, 12, 23));
        QCOMPARE(model.firstDayOfWeek(), Qt::Monday);
        // Each first day starts the month grid and the week on that weekday, and heads the first column.
        for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
            const auto first = static_cast<Qt::DayOfWeek>(day);
            model.setFirstDayOfWeek(first);
            model.setSpan(MonthModel::Span::Month);
            QCOMPARE(model.firstDay(), MonthModel::gridStart(QDate(2026, 12, 1), first));
            QCOMPARE(model.firstDay().dayOfWeek(), day);
            QVERIFY(model.firstDay() <= QDate(2026, 12, 1));
            QCOMPARE(model.headerData(0, Qt::Horizontal).toString(), QLocale().dayName(day, QLocale::ShortFormat));
            model.setSpan(MonthModel::Span::Week);
            QCOMPARE(model.firstDay().dayOfWeek(), day);
            QVERIFY(model.firstDay() <= QDate(2026, 12, 23) && model.lastDay() >= QDate(2026, 12, 23));
            QCOMPARE(model.columnCount(), 7);
        }
        // Sunday first: the week of Wednesday 23 December runs from the 20th to the 26th.
        model.setFirstDayOfWeek(Qt::Sunday);
        QCOMPARE(model.firstDay(), QDate(2026, 12, 20));
        QCOMPARE(model.lastDay(), QDate(2026, 12, 26));
    }

    void showsTheWorkWeek()
    {
        MonthModel model(nullptr);
        QAbstractItemModelTester tester(&model);
        model.setMonth(QDate(2026, 12, 23));
        model.setSpan(MonthModel::Span::WorkWeek);
        // The locale's working days: Monday to Friday.
        QCOMPARE(model.columnCount(), 5);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.firstDay(), QDate(2026, 12, 21));
        QCOMPARE(model.lastDay(), QDate(2026, 12, 25));
        QVERIFY(!model.indexOf(QDate(2026, 12, 26)).isValid());
        QCOMPARE(model.indexOf(QDate(2026, 12, 23)).column(), 2);
        QVERIFY(model.headerData(0, Qt::Horizontal).toString().contains(u"21"_s));

        // Other working days, in the order of the week.
        model.setFirstDayOfWeek(Qt::Sunday);
        model.setWorkDays({Qt::Thursday, Qt::Sunday, Qt::Monday, Qt::Tuesday, Qt::Wednesday});
        QCOMPARE(model.columnCount(), 5);
        QCOMPARE(model.firstDay(), QDate(2026, 12, 20));
        QCOMPARE(model.lastDay(), QDate(2026, 12, 24));
        model.setWorkDays({});
        QCOMPARE(model.columnCount(), 5);
    }

    void showsCustomSpans()
    {
        MonthModel model(nullptr);
        QAbstractItemModelTester tester(&model);
        model.setMonth(QDate(2026, 12, 23));
        model.setSpan(MonthModel::Span::Days);
        model.setCustomDays(4);
        QCOMPARE(model.columnCount(), 4);
        QCOMPARE(model.firstDay(), QDate(2026, 12, 23));
        QCOMPARE(model.lastDay(), QDate(2026, 12, 26));
        model.setCustomDays(40);
        QCOMPARE(model.customDays(), MonthModel::maximumDays);
        QCOMPARE(model.columnCount(), 14);
        model.setCustomDays(1);
        QCOMPARE(model.customDays(), MonthModel::minimumDays);

        model.setSpan(MonthModel::Span::Weeks);
        model.setCustomWeeks(3);
        QCOMPARE(model.rowCount(), 3);
        QCOMPARE(model.columnCount(), 7);
        QCOMPARE(model.firstDay(), QDate(2026, 12, 21));
        QCOMPARE(model.lastDay(), QDate(2027, 1, 10));
        // Every day of a custom span is its own, unlike the month grid's neighbours.
        QVERIFY(model.indexOf(QDate(2027, 1, 4)).data(MonthModel::InMonthRole).toBool());
        model.setCustomWeeks(9);
        QCOMPARE(model.customWeeks(), MonthModel::maximumWeeks);
        QCOMPARE(model.rowCount(), 6);
    }
};

QTEST_GUILESS_MAIN(MonthModelTest)

#include "monthmodeltest.moc"
