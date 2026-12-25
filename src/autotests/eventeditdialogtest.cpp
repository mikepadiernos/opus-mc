/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/eventeditdialog.h"

#include <KCalendarCore/Alarm>
#include <KCalendarCore/Recurrence>

#include <QBitArray>

#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTest>
#include <QTimeZone>
#include <QToolButton>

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
    void initTestCase()
    {
        // Reminder labels name times of day.
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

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

    void datePickersStartOnTheChosenDay()
    {
        const QTimeZone zone = QTimeZone::systemTimeZone();
        EventEditDialog dialog(EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), zone)), false);
        dialog.setFirstDayOfWeek(Qt::Sunday);
        for (const auto &name : {u"eventStart"_s, u"eventEnd"_s}) {
            QCOMPARE(dialog.findChild<QDateTimeEdit *>(name)->calendarWidget()->firstDayOfWeek(), Qt::Sunday);
        }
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

    void remindersAreChosenAndKept()
    {
        const QTimeZone zone = QTimeZone::systemTimeZone();
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), zone));
        {
            EventEditDialog dialog(event, false);
            auto reminder = dialog.findChild<QComboBox *>(u"eventReminder"_s);
            QCOMPARE(reminder->currentText(), u"None"_s);
            QVERIFY(dialog.editedEvent()->alarms().isEmpty());
            reminder->setCurrentIndex(reminder->findText(u"15 minutes before"_s));
            const auto edited = dialog.editedEvent();
            QCOMPARE(edited->alarms().size(), 1);
            QCOMPARE(edited->alarms().constFirst()->time(), QDateTime(QDate(2026, 12, 22), QTime(8, 45), zone));
            event = edited;
        }
        {
            // Shown again as chosen, and left alone when unchanged.
            EventEditDialog dialog(event, false);
            auto reminder = dialog.findChild<QComboBox *>(u"eventReminder"_s);
            QCOMPARE(reminder->currentText(), u"15 minutes before"_s);
            QVERIFY(*dialog.editedEvent()->alarms().constFirst() == *event->alarms().constFirst());
            // All-day events offer times of day instead.
            dialog.findChild<QCheckBox *>(u"eventAllDay"_s)->setChecked(true);
            QVERIFY(reminder->findText(u"The day before at 09:00"_s) >= 0);
        }
        {
            // Reminders the dialog cannot show are kept unless another choice is made.
            KCalendarCore::Event::Ptr fixed(event->clone());
            fixed->newAlarm()->setTime(QDateTime(QDate(2026, 12, 21), QTime(18, 0), zone));
            EventEditDialog dialog(fixed, false);
            auto reminder = dialog.findChild<QComboBox *>(u"eventReminder"_s);
            QCOMPARE(reminder->currentText(), u"Keep the current reminders"_s);
            QVERIFY(!dialog.findChild<QPushButton *>(u"eventAddReminder"_s)->isEnabled());
            QCOMPARE(dialog.editedEvent()->alarms().size(), 2);
            reminder->setCurrentIndex(0);
            QVERIFY(dialog.editedEvent()->alarms().isEmpty());
        }
    }

    void severalRemindersAreShownAndSet()
    {
        const QTimeZone zone = QTimeZone::systemTimeZone();
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), zone));
        event->newAlarm()->setStartOffset(KCalendarCore::Duration(-60 * 60));
        event->newAlarm()->setStartOffset(KCalendarCore::Duration(-24 * 3600));
        EventEditDialog dialog(event, false);
        // Each reminder in its own box, earliest first.
        QCOMPARE(dialog.findChild<QComboBox *>(u"eventReminder"_s)->currentText(), u"1 day before"_s);
        QCOMPARE(dialog.findChild<QComboBox *>(u"eventReminder2"_s)->currentText(), u"1 hour before"_s);
        QCOMPARE(dialog.editedEvent()->alarms().size(), 2);

        // A third, then remove the second.
        dialog.findChild<QPushButton *>(u"eventAddReminder"_s)->click();
        auto third = dialog.findChild<QComboBox *>(u"eventReminder3"_s);
        QVERIFY(third);
        QCOMPARE(third->currentText(), u"15 minutes before"_s);
        QCOMPARE(dialog.editedEvent()->alarms().size(), 3);
        dialog.findChildren<QToolButton *>(u"eventRemoveReminder"_s).constFirst()->click();
        const auto edited = dialog.editedEvent();
        QCOMPARE(edited->alarms().size(), 2);
        QList<qint64> offsets;
        for (const auto &alarm : edited->alarms()) {
            offsets.append(alarm->startOffset().asSeconds());
        }
        std::sort(offsets.begin(), offsets.end());
        QCOMPARE(offsets, (QList<qint64>{-24 * 3600, -15 * 60}));
    }

    void repeatRulesAreChosenAndKept()
    {
        const QTimeZone zone = QTimeZone::systemTimeZone();
        // Tuesday 22 December 2026.
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), zone));
        {
            EventEditDialog dialog(event, true);
            auto repeat = dialog.findChild<QComboBox *>(u"eventRepeat"_s);
            QCOMPARE(repeat->currentText(), u"Does not repeat"_s);
            QVERIFY(dialog.findChild<QSpinBox *>(u"eventRepeatEvery"_s)->isHidden());
            QVERIFY(!dialog.editedEvent()->recurs());

            repeat->setCurrentIndex(repeat->findText(u"Weekly"_s));
            // The start's day is chosen; add Thursday, every 2 weeks, 6 times.
            QVERIFY(dialog.findChild<QCheckBox *>(u"eventRepeatDay2"_s)->isChecked());
            dialog.findChild<QCheckBox *>(u"eventRepeatDay4"_s)->setChecked(true);
            dialog.findChild<QSpinBox *>(u"eventRepeatEvery"_s)->setValue(2);
            auto end = dialog.findChild<QComboBox *>(u"eventRepeatEnd"_s);
            end->setCurrentIndex(end->findText(u"After"_s));
            dialog.findChild<QSpinBox *>(u"eventRepeatCount"_s)->setValue(6);
            event = dialog.editedEvent();
        }
        QVERIFY(event->recurs());
        QCOMPARE(event->recurrence()->frequency(), 2);
        QCOMPARE(event->recurrence()->duration(), 6);
        {
            // Shown again as chosen, and an unchanged rule is left alone.
            EventEditDialog dialog(event, false);
            QCOMPARE(dialog.findChild<QComboBox *>(u"eventRepeat"_s)->currentText(), u"Weekly"_s);
            QVERIFY(dialog.findChild<QCheckBox *>(u"eventRepeatDay4"_s)->isChecked());
            QCOMPARE(dialog.findChild<QSpinBox *>(u"eventRepeatCount"_s)->value(), 6);
            QVERIFY(*dialog.editedEvent()->recurrence() == *event->recurrence());

            // An end before the start cannot be saved.
            auto end = dialog.findChild<QComboBox *>(u"eventRepeatEnd"_s);
            end->setCurrentIndex(end->findText(u"On"_s));
            dialog.findChild<QDateEdit *>(u"eventRepeatUntil"_s)->setDate(QDate(2026, 12, 1));
            QVERIFY(!saveButton(dialog)->isEnabled());
            dialog.findChild<QComboBox *>(u"eventRepeat"_s)->setCurrentIndex(0);
            QVERIFY(saveButton(dialog)->isEnabled());
            QVERIFY(!dialog.editedEvent()->recurs());
        }
        {
            // A rule the dialog cannot show is kept unless another is chosen.
            KCalendarCore::Event::Ptr secondTuesday(event->clone());
            QBitArray tuesday(7);
            tuesday.setBit(1);
            secondTuesday->recurrence()->setMonthly(1);
            secondTuesday->recurrence()->addMonthlyPos(2, tuesday);
            EventEditDialog dialog(secondTuesday, false);
            QCOMPARE(dialog.findChild<QComboBox *>(u"eventRepeat"_s)->currentText(), u"Keep the current repeat rule"_s);
            QVERIFY(*dialog.editedEvent()->recurrence() == *secondTuesday->recurrence());
        }
    }
};

QTEST_MAIN(EventEditDialogTest)

#include "eventeditdialogtest.moc"
