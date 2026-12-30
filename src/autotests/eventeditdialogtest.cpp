/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/eventeditdialog.h"
#include "systemzone.h"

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
#include <QListWidget>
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

    static Akonadi::Collection calendar(Akonadi::Collection::Id id, const QString &name, const QString &resource = {})
    {
        Akonadi::Collection collection(id);
        collection.setName(name);
        collection.setResource(resource);
        return collection;
    }

    const KCalendarCore::Person::List you{KCalendarCore::Person(u"Mike"_s, u"me@example.org"_s)};
    const QStringList yourEmails{u"me@example.org"_s};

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

    void invitesPeopleKeepingTheirAnswers()
    {
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), QTimeZone::systemTimeZone()));
        event->setOrganizer(KCalendarCore::Person(QString(), u"me@example.org"_s));
        event->addAttendee(KCalendarCore::Attendee(u"Ada Lovelace"_s, u"ada@example.org"_s, false, KCalendarCore::Attendee::Accepted));
        EventEditDialog dialog(event, false);
        dialog.setYou(you, yourEmails);
        auto invite = dialog.findChild<QLineEdit *>(u"eventInvite"_s);
        auto add = dialog.findChild<QPushButton *>(u"eventAddInvite"_s);
        auto invited = dialog.findChild<QListWidget *>(u"eventInvited"_s);
        QVERIFY(!invite->isHidden());
        QCOMPARE(invited->count(), 1);
        QCOMPARE(invited->item(0)->text(), u"Ada Lovelace <ada@example.org> (Accepted)"_s);
        QVERIFY(!add->isEnabled());

        invite->setText(u"Grace Hopper <grace@example.org>, alan@example.org, ADA@example.org"_s);
        QVERIFY(add->isEnabled());
        add->click();
        QVERIFY(invite->text().isEmpty());
        // Ada is invited already.
        QCOMPARE(invited->count(), 3);
        QCOMPARE(invited->item(1)->text(), u"Grace Hopper <grace@example.org> (New)"_s);

        invited->item(0)->setSelected(true);
        dialog.findChild<QPushButton *>(u"eventRemoveInvite"_s)->click();
        KCalendarCore::Event::Ptr edited = dialog.editedEvent();
        QCOMPARE(edited->attendeeCount(), 2);
        const KCalendarCore::Attendee grace = edited->attendees().constFirst();
        QCOMPARE(grace.name(), u"Grace Hopper"_s);
        QCOMPARE(grace.status(), KCalendarCore::Attendee::NeedsAction);
        QVERIFY(grace.RSVP());
        // Your identity with the organizer's address names it.
        QCOMPARE(edited->organizer().name(), u"Mike"_s);
        QCOMPARE(event->attendeeCount(), 1);

        // Invited again, Ada keeps her answer.
        invite->setText(u"ada@example.org"_s);
        QTest::keyClick(invite, Qt::Key_Return);
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        edited = dialog.editedEvent();
        QCOMPARE(edited->attendeeCount(), 3);
        QCOMPARE(edited->attendees().constLast().status(), KCalendarCore::Attendee::Accepted);
    }

    void newEventsAreOrganizedByYou()
    {
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), QTimeZone::systemTimeZone()));
        EventEditDialog dialog(event, true, {calendar(3, u"Home"_s)}, 3);
        dialog.setYou(you, yourEmails);
        QVERIFY(dialog.findChild<QLabel *>(u"eventOrganizer"_s)->isHidden());
        QVERIFY(dialog.editedEvent()->organizer().isEmpty());
        auto invite = dialog.findChild<QLineEdit *>(u"eventInvite"_s);
        invite->setText(u"ada@example.org"_s);
        dialog.findChild<QPushButton *>(u"eventAddInvite"_s)->click();
        QCOMPARE(dialog.findChild<QLabel *>(u"eventOrganizer"_s)->text(), u"Invitations come from Mike <me@example.org>."_s);
        const KCalendarCore::Event::Ptr edited = dialog.editedEvent();
        QCOMPARE(edited->organizer(), you.constFirst());
        QCOMPARE(edited->attendees().constFirst().email(), u"ada@example.org"_s);

        // Something other than addresses cannot be saved.
        invite->setText(u"Ada"_s);
        QVERIFY(!saveButton(dialog)->isEnabled());
        QVERIFY(!dialog.findChild<QPushButton *>(u"eventAddInvite"_s)->isEnabled());
        QVERIFY(!dialog.findChild<QLabel *>(u"eventProblem"_s)->text().isEmpty());
        invite->clear();
        QVERIFY(saveButton(dialog)->isEnabled());
    }

    void someoneElsesEventOnlyShowsWhoIsInvited()
    {
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), QTimeZone::systemTimeZone()));
        event->setOrganizer(KCalendarCore::Person(u"Ada Lovelace"_s, u"ada@example.org"_s));
        event->addAttendee(KCalendarCore::Attendee(u"Me"_s, u"me@example.org"_s, true, KCalendarCore::Attendee::Tentative));
        EventEditDialog dialog(event, false);
        dialog.setYou(you, yourEmails);
        QVERIFY(dialog.findChild<QLineEdit *>(u"eventInvite"_s)->isHidden() || dialog.findChild<QLineEdit *>(u"eventInvite"_s)->parentWidget()->isHidden());
        QVERIFY(dialog.findChild<QPushButton *>(u"eventRemoveInvite"_s)->isHidden());
        QCOMPARE(dialog.findChild<QListWidget *>(u"eventInvited"_s)->item(0)->text(), u"Me <me@example.org> (Maybe)"_s);
        QVERIFY(dialog.findChild<QLabel *>(u"eventOrganizer"_s)->text().contains(u"Ada Lovelace"_s));
        QCOMPARE(dialog.editedEvent()->organizer(), event->organizer());
    }

    void asksBeforeSendingInvitations()
    {
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), QTimeZone::systemTimeZone()));
        EventEditDialog dialog(event,
                               true,
                               {calendar(3, u"Home"_s, u"akonadi_ical_resource_0"_s), calendar(5, u"Nextcloud"_s, u"akonadi_davgroupware_resource_0"_s)},
                               5);
        dialog.setYou(you, yourEmails);
        QList<KMail::Invitations::Question> asked;
        bool send = false;
        dialog.setAsk([&asked, &send](const KMail::Invitations::Question &question) {
            asked.append(question);
            return send;
        });
        // Nobody invited, nothing asked.
        dialog.accept();
        QVERIFY(asked.isEmpty());
        QCOMPARE(dialog.result(), int(QDialog::Accepted));

        // People still typed are invited too; Don't Send goes back to the event.
        dialog.setResult(QDialog::Rejected);
        dialog.findChild<QLineEdit *>(u"eventInvite"_s)->setText(u"Ada Lovelace <ada@example.org>, Grace Hopper <grace@example.org>"_s);
        dialog.accept();
        QCOMPARE(asked.size(), 1);
        QCOMPARE(asked.constLast().text, u"Send the invitation to Ada Lovelace and Grace Hopper?"_s);
        QCOMPARE(asked.constLast().confirm, u"Send"_s);
        QCOMPARE(dialog.result(), int(QDialog::Rejected));
        QCOMPARE(dialog.editedEvent()->attendeeCount(), 2);

        // A calendar only on this computer says no one will be told.
        auto chooser = dialog.findChild<QComboBox *>(u"eventCalendar"_s);
        chooser->setCurrentIndex(chooser->findData(3));
        send = true;
        dialog.accept();
        QCOMPARE(asked.size(), 2);
        QCOMPARE(asked.constLast().text, u"Save without telling Ada Lovelace and Grace Hopper?"_s);
        QVERIFY(asked.constLast().detail.contains(u"only on this computer"_s));
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
    }

    void editingAsksAboutTheEventsCalendar()
    {
        auto event = EventEditDialog::newEvent(QDate(2026, 12, 22), QDateTime(QDate(2026, 12, 21), QTime(8, 0), QTimeZone::systemTimeZone()));
        event->setOrganizer(you.constFirst());
        event->addAttendee(KCalendarCore::Attendee(u"Ada Lovelace"_s, u"ada@example.org"_s, false, KCalendarCore::Attendee::Accepted));
        EventEditDialog dialog(event, false);
        dialog.setYou(you, yourEmails);
        dialog.setCalendar(calendar(5, u"Nextcloud"_s, u"akonadi_davgroupware_resource_0"_s));
        QList<KMail::Invitations::Question> asked;
        dialog.setAsk([&asked](const KMail::Invitations::Question &question) {
            asked.append(question);
            return true;
        });
        // A change that keeps who is invited asks nothing.
        dialog.findChild<QLineEdit *>(u"eventTitle"_s)->setText(u"Review"_s);
        dialog.accept();
        QVERIFY(asked.isEmpty());
        QCOMPARE(dialog.editedEvent()->attendees(), event->attendees());

        dialog.findChild<QListWidget *>(u"eventInvited"_s)->item(0)->setSelected(true);
        dialog.findChild<QPushButton *>(u"eventRemoveInvite"_s)->click();
        dialog.accept();
        QCOMPARE(asked.size(), 1);
        QCOMPARE(asked.constFirst().text, u"Tell Ada Lovelace they are no longer invited?"_s);
        QVERIFY(dialog.editedEvent()->attendees().isEmpty());
    }

    void unchangedTimesKeepTheEventsZone()
    {
        const QTimeZone newYork("America/New_York");
        if (!newYork.isValid()) {
            QSKIP("No time-zone data for America/New_York");
        }
        const SystemZone berlin("Europe/Berlin");
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        event->setSummary(u"Planning"_s);
        event->setDtStart(QDateTime(QDate(2026, 3, 5), QTime(9, 0), newYork));
        event->setDtEnd(QDateTime(QDate(2026, 3, 5), QTime(10, 0), newYork));
        EventEditDialog dialog(event, false);
        // Shown in the system zone.
        QCOMPARE(dialog.findChild<QDateTimeEdit *>(u"eventStart"_s)->dateTime().time(), QTime(15, 0));
        dialog.findChild<QLineEdit *>(u"eventTitle"_s)->setText(u"Planning review"_s);
        const KCalendarCore::Event::Ptr edited = dialog.editedEvent();
        QCOMPARE(edited->summary(), u"Planning review"_s);
        QCOMPARE(edited->dtStart(), event->dtStart());
        QCOMPARE(edited->dtStart().timeZone().id(), newYork.id());
        QCOMPARE(edited->dtEnd(), event->dtEnd());
        QCOMPARE(edited->dtEnd().timeZone().id(), newYork.id());

        // Floating times stay floating.
        KCalendarCore::Event::Ptr floating(new KCalendarCore::Event);
        floating->setDtStart(QDateTime(QDate(2026, 3, 5), QTime(9, 0)));
        floating->setDtEnd(QDateTime(QDate(2026, 3, 5), QTime(10, 0)));
        EventEditDialog floatingDialog(floating, false);
        floatingDialog.findChild<QLineEdit *>(u"eventTitle"_s)->setText(u"Stretch"_s);
        const KCalendarCore::Event::Ptr stretch = floatingDialog.editedEvent();
        QCOMPARE(stretch->dtStart().timeSpec(), Qt::LocalTime);
        QCOMPARE(stretch->dtStart().time(), QTime(9, 0));
        QCOMPARE(stretch->dtEnd().timeSpec(), Qt::LocalTime);
    }

    void changedTimesKeepTheEventsZone()
    {
        const QTimeZone newYork("America/New_York");
        if (!newYork.isValid()) {
            QSKIP("No time-zone data for America/New_York");
        }
        const SystemZone berlin("Europe/Berlin");
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        event->setDtStart(QDateTime(QDate(2026, 3, 5), QTime(9, 0), newYork));
        event->setDtEnd(QDateTime(QDate(2026, 3, 5), QTime(10, 0), newYork));
        EventEditDialog dialog(event, false);
        // A week later at the same time here, after New York's clocks went forward on 8 March.
        dialog.findChild<QDateTimeEdit *>(u"eventStart"_s)->setDateTime(QDateTime(QDate(2026, 3, 12), QTime(15, 0), QTimeZone::systemTimeZone()));
        const KCalendarCore::Event::Ptr edited = dialog.editedEvent();
        QCOMPARE(edited->dtStart(), QDateTime(QDate(2026, 3, 12), QTime(10, 0), newYork));
        QCOMPARE(edited->dtStart().timeZone().id(), newYork.id());
        QCOMPARE(edited->dtStart().time(), QTime(10, 0));
        QCOMPARE(edited->dtEnd(), QDateTime(QDate(2026, 3, 12), QTime(11, 0), newYork));
        QCOMPARE(edited->dtEnd().timeZone().id(), newYork.id());

        // A floating time changed stays floating, at the time entered.
        KCalendarCore::Event::Ptr floating(new KCalendarCore::Event);
        floating->setDtStart(QDateTime(QDate(2026, 3, 5), QTime(9, 0)));
        floating->setDtEnd(QDateTime(QDate(2026, 3, 5), QTime(10, 0)));
        EventEditDialog floatingDialog(floating, false);
        floatingDialog.findChild<QDateTimeEdit *>(u"eventStart"_s)->setDateTime(QDateTime(QDate(2026, 3, 5), QTime(11, 0), QTimeZone::systemTimeZone()));
        const KCalendarCore::Event::Ptr later = floatingDialog.editedEvent();
        QCOMPARE(later->dtStart().timeSpec(), Qt::LocalTime);
        QCOMPARE(later->dtStart().time(), QTime(11, 0));
        QCOMPARE(later->dtEnd().timeSpec(), Qt::LocalTime);
        QCOMPARE(later->dtEnd().time(), QTime(12, 0));
    }

    void allDayEventsStayOnTheirDates()
    {
        // Far enough apart that 00:00 there is the day before here.
        const QTimeZone kiritimati("Pacific/Kiritimati");
        if (!kiritimati.isValid()) {
            QSKIP("No time-zone data for Pacific/Kiritimati");
        }
        const SystemZone losAngeles("America/Los_Angeles");
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        event->setDtStart(QDateTime(QDate(2026, 12, 22), QTime(0, 0), kiritimati));
        event->setDtEnd(QDateTime(QDate(2026, 12, 23), QTime(0, 0), kiritimati));
        event->setAllDay(true);
        EventEditDialog dialog(event, false);
        auto start = dialog.findChild<QDateTimeEdit *>(u"eventStart"_s);
        auto end = dialog.findChild<QDateTimeEdit *>(u"eventEnd"_s);
        QCOMPARE(start->date(), QDate(2026, 12, 22));
        QCOMPARE(end->date(), QDate(2026, 12, 23));
        dialog.findChild<QLineEdit *>(u"eventTitle"_s)->setText(u"Holiday"_s);
        KCalendarCore::Event::Ptr edited = dialog.editedEvent();
        QVERIFY(edited->allDay());
        QCOMPARE(edited->dtStart(), event->dtStart());
        QCOMPARE(edited->dtEnd(), event->dtEnd());

        end->setDate(QDate(2026, 12, 24));
        edited = dialog.editedEvent();
        QVERIFY(edited->allDay());
        QCOMPARE(edited->dtStart(), event->dtStart());
        QCOMPARE(edited->dtEnd().date(), QDate(2026, 12, 24));
        QCOMPARE(edited->dtEnd().timeZone().id(), kiritimati.id());
    }
};

QTEST_MAIN(EventEditDialogTest)

#include "eventeditdialogtest.moc"
