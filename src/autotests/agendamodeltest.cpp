/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/agendamodel.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/MemoryCalendar>
#include <KCalendarCore/Todo>

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::AgendaModel;

class AgendaModelTest : public QObject
{
    Q_OBJECT
private:
    // A Monday.
    const QDate mToday = QDate(2026, 12, 21);

    static KCalendarCore::Event::Ptr event(const QString &summary, const QDateTime &start, const QDateTime &end)
    {
        auto event = KCalendarCore::Event::Ptr(new KCalendarCore::Event);
        event->setSummary(summary);
        event->setDtStart(start);
        event->setDtEnd(end);
        return event;
    }

    static KCalendarCore::Event::Ptr allDay(const QString &summary, QDate first, QDate last)
    {
        auto event = KCalendarCore::Event::Ptr(new KCalendarCore::Event);
        event->setSummary(summary);
        event->setDtStart(first.startOfDay());
        event->setDtEnd(last.startOfDay());
        event->setAllDay(true);
        return event;
    }

    QDateTime at(int days, int hour) const
    {
        return QDateTime(mToday.addDays(days), QTime(hour, 0), QTimeZone::systemTimeZone());
    }

    static QStringList titles(const QStandardItemModel &model, int group)
    {
        QStringList found;
        const QStandardItem *parent = model.item(group, AgendaModel::WhenColumn);
        for (int row = 0; row < parent->rowCount(); ++row) {
            found.append(parent->child(row, AgendaModel::WhatColumn)->text());
        }
        return found;
    }

private Q_SLOTS:
    void initTestCase()
    {
        // The week starts on Monday here.
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

    void groupsFollowTheWeek()
    {
        QCOMPARE(AgendaModel::groupOf(mToday, mToday), AgendaModel::Today);
        QCOMPARE(AgendaModel::groupOf(mToday.addDays(1), mToday), AgendaModel::Tomorrow);
        QCOMPARE(AgendaModel::groupOf(mToday.addDays(6), mToday), AgendaModel::ThisWeek);
        QCOMPARE(AgendaModel::groupOf(mToday.addDays(7), mToday), AgendaModel::Later);
        // On a Sunday, Monday is tomorrow and the week is over.
        const QDate sunday = mToday.addDays(6);
        QCOMPARE(AgendaModel::groupOf(sunday.addDays(1), sunday), AgendaModel::Tomorrow);
        QCOMPARE(AgendaModel::groupOf(sunday.addDays(2), sunday), AgendaModel::Later);
    }

    void groupsFollowTheChosenFirstDay()
    {
        QCOMPARE(mToday.dayOfWeek(), int(Qt::Monday));
        // Weeks from Sunday: this week ends on Saturday.
        QCOMPARE(AgendaModel::groupOf(mToday.addDays(5), mToday, Qt::Sunday), AgendaModel::ThisWeek);
        QCOMPARE(AgendaModel::groupOf(mToday.addDays(6), mToday, Qt::Sunday), AgendaModel::Later);
        // Weeks from Tuesday: on Monday the week ends today, so Tuesday is tomorrow and Wednesday later.
        QCOMPARE(AgendaModel::groupOf(mToday.addDays(1), mToday, Qt::Tuesday), AgendaModel::Tomorrow);
        QCOMPARE(AgendaModel::groupOf(mToday.addDays(2), mToday, Qt::Tuesday), AgendaModel::Later);
        // Every first day puts the next seven days in Today to Later in order.
        for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
            AgendaModel::Group previous = AgendaModel::Today;
            for (int offset = 0; offset < 14; ++offset) {
                const AgendaModel::Group group = AgendaModel::groupOf(mToday.addDays(offset), mToday, static_cast<Qt::DayOfWeek>(day));
                QVERIFY(group >= previous);
                previous = group;
            }
            QCOMPARE(previous, AgendaModel::Later);
        }
        AgendaModel model(nullptr);
        model.setFirstDayOfWeek(Qt::Sunday);
        QCOMPARE(model.firstDayOfWeek(), Qt::Sunday);
    }

    void listsUpcomingOccurrencesByGroup()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto standup = event(u"Standup"_s, at(0, 9), at(0, 10));
        standup->recurrence()->setDaily(1);
        standup->recurrence()->setDuration(3);
        calendar->addEvent(standup);
        calendar->addEvent(allDay(u"Holiday"_s, mToday, mToday));
        calendar->addEvent(allDay(u"Trip"_s, mToday.addDays(-1), mToday.addDays(1)));
        calendar->addEvent(event(u"Lunch"_s, at(1, 12), at(1, 13)));
        calendar->addEvent(event(u"Review"_s, at(3, 15), at(3, 16)));
        calendar->addEvent(event(u"Planning"_s, at(20, 10), at(20, 11)));
        calendar->addEvent(event(u"Yesterday"_s, at(-1, 10), at(-1, 11)));
        calendar->addEvent(event(u"Far away"_s, at(100, 10), at(100, 11)));
        auto todo = KCalendarCore::Todo::Ptr(new KCalendarCore::Todo);
        todo->setSummary(u"A task"_s);
        todo->setDtDue(at(0, 18));
        calendar->addTodo(todo);

        AgendaModel model(calendar);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setToday(mToday);

        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(model.item(0)->data(AgendaModel::GroupRole).toInt(), int(AgendaModel::Today));
        QVERIFY2(titles(model, 0) == (QStringList{u"Trip"_s, u"Holiday"_s, u"Standup"_s}), qPrintable(titles(model, 0).join(u", "_s)));
        QCOMPARE(titles(model, 1), (QStringList{u"Standup"_s, u"Lunch"_s}));
        QCOMPARE(titles(model, 2), (QStringList{u"Standup"_s, u"Review"_s}));
        QCOMPARE(titles(model, 3), QStringList{u"Planning"_s});
        QCOMPARE(model.occurrenceCount(), 8);
        QCOMPARE(model.item(0, AgendaModel::WhatColumn)->text(), u"3 events"_s);
        // The pinned Today and Upcoming count these (#566).
        QCOMPARE(model.occurrenceCount(AgendaModel::Today), 3);
        QCOMPARE(model.occurrenceCount(AgendaModel::Tomorrow), 2);
        QCOMPARE(model.occurrenceCount(AgendaModel::Later), 1);

        const QStandardItem *today = model.item(0);
        QCOMPARE(today->child(0)->text(), u"All day"_s);
        QVERIFY(today->child(0)->data(AgendaModel::AllDayRole).toBool());
        QCOMPARE(today->child(2)->data(AgendaModel::StartRole).toDateTime(), at(0, 9));
        QVERIFY(today->child(2)->text().contains(u"09:00"_s));
        QVERIFY(today->child(2)->data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>() == standup);
        // Later days name their date.
        QVERIFY(model.item(2)->child(1)->text().startsWith(u"Thu 24 Dec"_s));

        // A filter, such as the pinned Invitations (#578), lists only what it accepts.
        model.setFilter([](const KCalendarCore::Incidence::Ptr &incidence) {
            return incidence->summary() == u"Lunch"_s;
        });
        QVERIFY(model.isFiltered());
        QCOMPARE(model.occurrenceCount(), 1);
        QCOMPARE(titles(model, 0), QStringList{u"Lunch"_s});
        model.setFilter({});
        QVERIFY(!model.isFiltered());
        QCOMPARE(model.occurrenceCount(), 8);

        // A shorter range drops what lies beyond it.
        model.setDays(7);
        QCOMPARE(model.rowCount(), 3);
    }

    void followsCalendarChanges()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        AgendaModel model(calendar);
        model.setToday(mToday);
        QCOMPARE(model.rowCount(), 0);
        QCOMPARE(model.occurrenceCount(AgendaModel::Today), 0);
        QSignalSpy rebuilt(&model, &AgendaModel::rebuilt);

        auto added = event(u"Added"_s, at(0, 14), at(0, 15));
        calendar->addEvent(added);
        QTRY_COMPARE(model.occurrenceCount(), 1);
        QVERIFY(rebuilt.count() >= 1);
        QCOMPARE(model.occurrenceCount(AgendaModel::Today), 1);
        added->setSummary(u"Renamed"_s);
        QTRY_COMPARE(titles(model, 0), QStringList{u"Renamed"_s});
        calendar->deleteEvent(added);
        QTRY_COMPARE(model.rowCount(), 0);
    }
};

QTEST_GUILESS_MAIN(AgendaModelTest)

#include "agendamodeltest.moc"
