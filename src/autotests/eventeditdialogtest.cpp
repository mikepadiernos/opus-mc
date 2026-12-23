/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/eventeditdialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::EventEditDialog;

class EventEditDialogTest : public QObject
{
    Q_OBJECT
private:
    static QPushButton *saveButton(const EventEditDialog &dialog)
    {
        const auto buttons = dialog.findChildren<QPushButton *>();
        for (QPushButton *button : buttons) {
            if (button->text().contains(u"Save"_s)) {
                return button;
            }
        }
        return nullptr;
    }

    static Akonadi::Collection calendar(Akonadi::Collection::Id id, const QString &name)
    {
        Akonadi::Collection collection(id);
        collection.setName(name);
        return collection;
    }

private Q_SLOTS:
    void newEventsStartAtTheNextHour()
    {
        const QTimeZone zone = QTimeZone::systemTimeZone();
        const QDate today(2026, 12, 22);
        auto event = EventEditDialog::newEvent(today, QDateTime(today, QTime(14, 20), zone));
        QCOMPARE(event->dtStart(), QDateTime(today, QTime(15, 0), zone));
        QCOMPARE(event->dtEnd(), QDateTime(today, QTime(16, 0), zone));
        event = EventEditDialog::newEvent(today.addDays(2), QDateTime(today, QTime(14, 20), zone));
        QCOMPARE(event->dtStart(), QDateTime(today.addDays(2), QTime(9, 0), zone));
        // Late in the evening, the next day's morning is not chosen for today.
        event = EventEditDialog::newEvent(today, QDateTime(today, QTime(23, 30), zone));
        QCOMPARE(event->dtStart().date(), today);
    }

    void newEventGoesToTheChosenCalendar()
    {
        const QTimeZone zone = QTimeZone::systemTimeZone();
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), zone));
        EventEditDialog dialog(event, true, {calendar(3, u"Home"_s), calendar(5, u"Work"_s)}, 5);
        QCOMPARE(dialog.chosenCalendar().id(), 5);
        QVERIFY(saveButton(dialog)->isEnabled());

        dialog.findChild<QLineEdit *>(u"eventTitle"_s)->setText(u"  Dentist  "_s);
        dialog.findChild<QLineEdit *>(u"eventLocation"_s)->setText(u"Main Street"_s);
        dialog.findChild<QPlainTextEdit *>(u"eventDescription"_s)->setPlainText(u"Bring the card"_s);
        // Moving the start keeps the length.
        auto start = dialog.findChild<QDateTimeEdit *>(u"eventStart"_s);
        start->setDateTime(QDateTime(QDate(2026, 12, 22), QTime(11, 0), zone));
        const KCalendarCore::Event::Ptr edited = dialog.editedEvent();
        QCOMPARE(edited->summary(), u"Dentist"_s);
        QCOMPARE(edited->location(), u"Main Street"_s);
        QCOMPARE(edited->description(), u"Bring the card"_s);
        QCOMPARE(edited->dtStart(), QDateTime(QDate(2026, 12, 22), QTime(11, 0), zone));
        QCOMPARE(edited->dtEnd(), QDateTime(QDate(2026, 12, 22), QTime(12, 0), zone));
        QCOMPARE(edited->uid(), event->uid());
        QVERIFY(event->summary().isEmpty());
    }

    void endBeforeStartIsRefused()
    {
        const QTimeZone zone = QTimeZone::systemTimeZone();
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), zone));
        EventEditDialog dialog(event, false);
        dialog.findChild<QDateTimeEdit *>(u"eventEnd"_s)->setDateTime(QDateTime(QDate(2026, 12, 22), QTime(8, 0), zone));
        QVERIFY(!saveButton(dialog)->isEnabled());
        QVERIFY(!dialog.findChild<QLabel *>(u"eventProblem"_s)->text().isEmpty());
        // Editing hides the calendar choice.
        QVERIFY(dialog.findChild<QComboBox *>(u"eventCalendar"_s)->isHidden());
    }

    void allDayEventsKeepTheirLastDay()
    {
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), QTimeZone::systemTimeZone()));
        EventEditDialog dialog(event, false);
        dialog.findChild<QCheckBox *>(u"eventAllDay"_s)->setChecked(true);
        dialog.findChild<QDateTimeEdit *>(u"eventEnd"_s)->setDate(QDate(2026, 12, 24));
        const KCalendarCore::Event::Ptr edited = dialog.editedEvent();
        QVERIFY(edited->allDay());
        QCOMPARE(edited->dtStart().date(), QDate(2026, 12, 22));
        QCOMPARE(edited->dtEnd().date(), QDate(2026, 12, 24));
    }

    void noCalendarMeansNoSave()
    {
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), QTimeZone::systemTimeZone()));
        EventEditDialog dialog(event, true, {});
        QVERIFY(!saveButton(dialog)->isEnabled());
    }
};

QTEST_MAIN(EventEditDialogTest)

#include "eventeditdialogtest.moc"
