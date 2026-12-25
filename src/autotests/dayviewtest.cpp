/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/dayview.h"

#include <KCalendarCore/Event>

#include <QSignalSpy>
#include <QTest>
#include <QTimeZone>
#include <QToolButton>

using namespace Qt::Literals::StringLiterals;
using KMail::DayView;
using KMail::MonthModel;

class DayViewTest : public QObject
{
    Q_OBJECT

    const QDate mDay = QDate(2026, 12, 23);

    static QDateTime at(QDate date, int hour, int minute = 0)
    {
        return QDateTime(date, QTime(hour, minute), QTimeZone::systemTimeZone());
    }

    static MonthModel::Occurrence occurrence(const QString &summary, const QDateTime &start, const QDateTime &end, bool allDay = false)
    {
        auto event = KCalendarCore::Event::Ptr(new KCalendarCore::Event);
        event->setSummary(summary);
        event->setDtStart(start);
        event->setDtEnd(end);
        event->setAllDay(allDay);
        return {event, start, end, allDay};
    }

    static DayView::Placement placementOf(const QList<DayView::Placement> &placements, int index)
    {
        for (const DayView::Placement &placement : placements) {
            if (placement.index == index) {
                return placement;
            }
        }
        return {};
    }

private Q_SLOTS:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

    void placesOverlappingEventsSideBySide()
    {
        const QList<MonthModel::Occurrence> occurrences{
            occurrence(u"A"_s, at(mDay, 9), at(mDay, 10)),
            occurrence(u"B"_s, at(mDay, 9, 30), at(mDay, 11)),
            occurrence(u"C"_s, at(mDay, 10), at(mDay, 10, 30)),
            occurrence(u"Lunch"_s, at(mDay, 13), at(mDay, 14)),
            occurrence(u"Holiday"_s, QDateTime(mDay, {}), QDateTime(mDay, {}), true),
            occurrence(u"Late"_s, at(mDay.addDays(-1), 22), at(mDay, 2)),
            occurrence(u"Night"_s, at(mDay, 23), at(mDay.addDays(1), 1)),
            occurrence(u"Ended"_s, at(mDay.addDays(-1), 22), at(mDay, 0)),
            occurrence(u"Reminder"_s, at(mDay, 15), at(mDay, 15)),
            occurrence(u"Call"_s, at(mDay, 15, 15), at(mDay, 16)),
        };
        const QList<DayView::Placement> placements = DayView::layOut(occurrences, mDay);
        // Whole-day events and one that ended as the day began are not placed.
        QCOMPARE(placements.size(), 8);
        QCOMPARE(placementOf(placements, 4).index, -1);
        QCOMPARE(placementOf(placements, 7).index, -1);

        const DayView::Placement a = placementOf(placements, 0);
        const DayView::Placement b = placementOf(placements, 1);
        const DayView::Placement c = placementOf(placements, 2);
        QCOMPARE(a.startHour, 9.0);
        QCOMPARE(a.endHour, 10.0);
        QCOMPARE(b.startHour, 9.5);
        QCOMPARE(a.column, 0);
        QCOMPARE(b.column, 1);
        // C starts as A ends, so it takes A's column; the three share two.
        QCOMPARE(c.column, 0);
        QCOMPARE(a.columns, 2);
        QCOMPARE(b.columns, 2);
        QCOMPARE(c.columns, 2);
        QCOMPARE(placementOf(placements, 3).columns, 1);

        // Parts outside the day are cut off.
        QCOMPARE(placementOf(placements, 5).startHour, 0.0);
        QCOMPARE(placementOf(placements, 5).endHour, 2.0);
        QCOMPARE(placementOf(placements, 6).startHour, 23.0);
        QCOMPARE(placementOf(placements, 6).endHour, 24.0);
        // An event without length is drawn half an hour long, so it sits beside one starting then.
        QCOMPARE(placementOf(placements, 8).columns, 2);
        QCOMPARE(placementOf(placements, 9).column, 1);
    }

    void showsEventsAsButtons()
    {
        DayView view;
        view.resize(500, 600);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const QList<MonthModel::Occurrence> occurrences{
            occurrence(u"Holiday"_s, QDateTime(mDay, {}), QDateTime(mDay, {}), true),
            occurrence(u"Standup"_s, at(mDay, 9), at(mDay, 10)),
            occurrence(u"Review"_s, at(mDay, 9, 30), at(mDay, 11)),
        };
        view.setOccurrences(mDay, occurrences);
        QCOMPARE(view.day(), mDay);
        QCOMPARE(view.button(0)->parentWidget()->objectName(), u"dayAllDay"_s);
        QCOMPARE(view.button(0)->text(), u"Holiday"_s);
        QCOMPARE(view.button(1)->text(), u"09:00–10:00 Standup"_s);
        QCOMPARE(view.button(1)->accessibleName(), u"09:00–10:00, Standup"_s);
        // An hour tall, and side by side with the overlapping event.
        QCOMPARE(view.button(1)->y(), 9 * view.hourHeight());
        QVERIFY(qAbs(view.button(1)->height() - view.hourHeight()) <= 1);
        QVERIFY(view.button(2)->x() > view.button(1)->x());
        QCOMPARE(view.button(2)->y(), int(9.5 * view.hourHeight()));

        QSignalSpy chosen(&view, &DayView::occurrenceChosen);
        QSignalSpy activated(&view, &DayView::occurrenceActivated);
        view.button(2)->click();
        QCOMPARE(chosen.constLast().at(0).toDate(), mDay);
        QCOMPARE(chosen.constLast().at(1).toInt(), 2);
        QVERIFY(view.button(2)->isChecked());
        QVERIFY(!view.button(1)->isChecked());
        view.button(1)->setFocus();
        QTest::keyClick(view.button(1), Qt::Key_Return);
        QCOMPARE(activated.constLast().at(1).toInt(), 1);
        QVERIFY(view.button(1)->isChecked());

        // Choosing from outside marks without reporting.
        const int reported = static_cast<int>(chosen.size());
        view.setCurrent(2);
        QVERIFY(view.button(2)->isChecked());
        QCOMPARE(chosen.size(), reported);

        // Double-clicking an empty hour asks for an event at that hour.
        QSignalSpy requested(&view, &DayView::newEventRequested);
        auto canvas = view.findChild<QWidget *>(u"dayCanvas"_s);
        QTest::mouseDClick(canvas, Qt::LeftButton, {}, QPoint(canvas->width() - 5, 14 * view.hourHeight() + 5));
        QCOMPARE(requested.size(), 1);
        QCOMPARE(requested.constFirst().at(0).toDateTime(), at(mDay, 14));

        // One day has no header; its date is shown above the view.
        QVERIFY(view.findChild<QWidget *>(u"dayHeader"_s)->isHidden());

        // Another day, with no events: no buttons, and no whole-day row.
        view.setOccurrences(mDay.addDays(1), {});
        QVERIFY(!view.button(0));
        QVERIFY(view.findChild<QWidget *>(u"dayAllDay"_s)->isHidden());
    }

    void showsSeveralDaysSideBySide()
    {
        DayView view;
        view.resize(900, 600);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        const QDate monday = mDay.addDays(-2);
        const QDate tuesday = mDay.addDays(-1);
        const QList<QDate> days{monday, tuesday, mDay};
        const QList<QList<MonthModel::Occurrence>> occurrences{
            {occurrence(u"Standup"_s, at(monday, 9), at(monday, 10))},
            {},
            {occurrence(u"Holiday"_s, QDateTime(mDay, {}), QDateTime(mDay, {}), true), occurrence(u"Review"_s, at(mDay, 9), at(mDay, 10))},
        };
        view.setDays(days, occurrences);
        QCOMPARE(view.days(), days);
        QCOMPARE(view.day(), monday);
        QVERIFY(view.findChild<QWidget *>(u"dayHeader"_s)->isVisible());
        QVERIFY(view.findChild<QWidget *>(u"dayAllDay"_s)->isVisible());

        // The same hour on different days, in their own columns.
        QToolButton *standup = view.button(monday, 0);
        QToolButton *review = view.button(mDay, 1);
        QCOMPARE(standup->y(), review->y());
        QVERIFY(review->x() > standup->x() + standup->width());
        QVERIFY(!view.button(tuesday, 0));
        // The whole-day event sits above its own day.
        QToolButton *holiday = view.button(mDay, 0);
        QCOMPARE(holiday->parentWidget()->objectName(), u"dayAllDay"_s);
        QVERIFY(qAbs(holiday->x() - review->x()) <= 1);
        // Screen readers hear the day too.
        QVERIFY(review->accessibleName().startsWith(QLocale().toString(mDay)));

        QSignalSpy chosen(&view, &DayView::occurrenceChosen);
        review->click();
        QCOMPARE(chosen.constLast().at(0).toDate(), mDay);
        QCOMPARE(chosen.constLast().at(1).toInt(), 1);
        QVERIFY(review->isChecked());
        view.setCurrent(monday, 0);
        QVERIFY(standup->isChecked());
        QVERIFY(!review->isChecked());

        // The same days and events keep their buttons, so focus and the choice stay.
        view.setDays(days, occurrences);
        QCOMPARE(view.button(monday, 0), standup);
        QVERIFY(standup->isChecked());

        // Double-clicking an empty hour asks for an event on that column's day.
        QSignalSpy requested(&view, &DayView::newEventRequested);
        auto canvas = view.findChild<QWidget *>(u"dayCanvas"_s);
        const int tuesdayX = (standup->x() + review->x()) / 2;
        QTest::mouseDClick(canvas, Qt::LeftButton, {}, QPoint(tuesdayX, 15 * view.hourHeight() + 5));
        QCOMPARE(requested.size(), 1);
        QCOMPARE(requested.constFirst().at(0).toDateTime(), at(tuesday, 15));
    }
};

QTEST_MAIN(DayViewTest)

#include "dayviewtest.moc"
