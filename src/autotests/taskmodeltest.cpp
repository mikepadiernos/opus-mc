/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../tasks/taskmodel.h"
#include "../calendar/eventreminders.h"
#include "../tasks/taskeditdialog.h"

#include <KCalendarCore/Alarm>
#include <KCalendarCore/MemoryCalendar>

#include <QAbstractItemModelTester>
#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QLineEdit>
#include <QLocale>
#include <QPlainTextEdit>
#include <QSignalSpy>
#include <QTest>
#include <QTimeEdit>
#include <QTimeZone>
#include <QTimer>

using namespace Qt::Literals::StringLiterals;
using KMail::TaskEditDialog;
using KMail::TaskModel;

class TaskModelTest : public QObject
{
    Q_OBJECT
private:
    const QDate mToday = QDate(2026, 12, 22);

    static KCalendarCore::Todo::Ptr task(const QString &summary, QDate due = {}, int priority = 0)
    {
        KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
        todo->setSummary(summary);
        if (due.isValid()) {
            todo->setDtDue(due.startOfDay(), true);
            todo->setAllDay(true);
        }
        todo->setPriority(priority);
        return todo;
    }

    static QStringList titles(const QStandardItemModel &model, int group)
    {
        QStringList found;
        const QStandardItem *parent = model.item(group, TaskModel::TitleColumn);
        for (int row = 0; row < parent->rowCount(); ++row) {
            found.append(parent->child(row, TaskModel::TitleColumn)->text());
        }
        return found;
    }

private Q_SLOTS:
    void pinnedViewsListTheirTasks()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        calendar->addTodo(task(u"Late report"_s, mToday.addDays(-2)));
        calendar->addTodo(task(u"Pay rent"_s, mToday));
        calendar->addTodo(task(u"Book trip"_s, mToday.addDays(5)));
        calendar->addTodo(task(u"Someday"_s));
        auto done = task(u"Done earlier"_s, mToday.addDays(-1));
        done->setCompleted(QDateTime(mToday.addDays(-1), QTime(10, 0), QTimeZone::UTC));
        calendar->addTodo(done);

        using Scope = TaskModel::Scope;
        QVERIFY(TaskModel::inScope(done, Scope::AllTasks, mToday));
        QVERIFY(!TaskModel::inScope(done, Scope::DueToday, mToday));
        QVERIFY(!TaskModel::inScope(done, Scope::PastDue, mToday));

        TaskModel model(calendar);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setToday(mToday);
        QCOMPARE(model.scope(), Scope::AllTasks);
        QCOMPARE(model.taskCount(), 5);
        // Counts are open tasks, whatever the view.
        QCOMPARE(model.openCount(Scope::AllTasks), 4);
        QCOMPARE(model.openCount(Scope::DueToday), 2);
        QCOMPARE(model.openCount(Scope::PastDue), 1);
        QCOMPARE(model.openCount(Scope::Scheduled), 3);

        model.setScope(Scope::DueToday);
        QCOMPARE(model.taskCount(), 2);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(titles(model, 0), QStringList{u"Late report"_s});
        QCOMPARE(titles(model, 1), QStringList{u"Pay rent"_s});
        model.setScope(Scope::PastDue);
        QCOMPARE(model.taskCount(), 1);
        model.setScope(Scope::Scheduled);
        QCOMPARE(model.taskCount(), 3);
        QCOMPARE(model.openCount(Scope::AllTasks), 4);

        // With the tag filter too.
        auto tagged = task(u"Tagged"_s, mToday);
        tagged->setCategories({u"Home"_s});
        calendar->addTodo(tagged);
        model.setTag(u"home"_s);
        QTRY_COMPARE(model.taskCount(), 1);
        model.setScope(Scope::PastDue);
        QCOMPARE(model.taskCount(), 0);
        model.setTag(QString());
        model.setScope(Scope::AllTasks);
        QCOMPARE(model.taskCount(), 6);
    }

    void groupsTasksByDueDate()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        calendar->addTodo(task(u"Late report"_s, mToday.addDays(-2)));
        calendar->addTodo(task(u"Pay rent"_s, mToday, 9));
        calendar->addTodo(task(u"Call bank"_s, mToday, 1));
        calendar->addTodo(task(u"Book trip"_s, mToday.addDays(5)));
        calendar->addTodo(task(u"Plan party"_s, mToday.addDays(1)));
        calendar->addTodo(task(u"Someday"_s));
        calendar->addTodo(task(u"Urgent someday"_s, {}, 1));
        auto done = task(u"Done earlier"_s, mToday.addDays(-1));
        done->setCompleted(QDateTime(mToday.addDays(-1), QTime(10, 0), QTimeZone::UTC));
        calendar->addTodo(done);
        auto doneLater = task(u"Done later"_s);
        doneLater->setCompleted(QDateTime(mToday, QTime(8, 0), QTimeZone::UTC));
        calendar->addTodo(doneLater);

        TaskModel model(calendar);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setToday(mToday);
        QCOMPARE(model.rowCount(), 5);
        QCOMPARE(model.item(0)->data(TaskModel::GroupRole).toInt(), int(TaskModel::Overdue));
        QCOMPARE(titles(model, 0), QStringList{u"Late report"_s});
        // Same day: higher priority first.
        QCOMPARE(titles(model, 1), (QStringList{u"Call bank"_s, u"Pay rent"_s}));
        QCOMPARE(titles(model, 2), (QStringList{u"Plan party"_s, u"Book trip"_s}));
        QCOMPARE(titles(model, 3), (QStringList{u"Urgent someday"_s, u"Someday"_s}));
        // Completed: newest first.
        QCOMPARE(titles(model, 4), (QStringList{u"Done later"_s, u"Done earlier"_s}));
        QCOMPARE(model.taskCount(), 9);
        QCOMPARE(model.item(1, TaskModel::DueColumn)->text(), u"2 tasks"_s);
        QCOMPARE(model.item(4)->child(0)->checkState(), Qt::Checked);
        QCOMPARE(model.item(1)->child(0)->checkState(), Qt::Unchecked);
    }

    void checkingAsksToComplete()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto todo = task(u"Water plants"_s, mToday);
        calendar->addTodo(todo);
        TaskModel model(calendar);
        model.setToday(mToday);
        QSignalSpy requested(&model, &TaskModel::completionRequested);
        const QModelIndex index = model.index(0, TaskModel::TitleColumn, model.index(0, 0));
        QVERIFY(model.setData(index, Qt::Checked, Qt::CheckStateRole));
        QCOMPARE(requested.count(), 1);
        QVERIFY(requested.at(0).at(0).value<KCalendarCore::Todo::Ptr>() == todo);
        QVERIFY(requested.at(0).at(1).toBool());
        // The box waits for the calendar.
        QCOMPARE(index.data(Qt::CheckStateRole).value<Qt::CheckState>(), Qt::Unchecked);

        todo->setCompleted(QDateTime::currentDateTimeUtc());
        calendar->setModified(true);
        todo->setRevision(todo->revision() + 1);
        QTRY_COMPARE(model.item(0)->data(TaskModel::GroupRole).toInt(), int(TaskModel::Completed));
    }

    void followsCalendarChanges()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        TaskModel model(calendar);
        model.setToday(mToday);
        QCOMPARE(model.rowCount(), 0);
        auto added = task(u"Added"_s);
        calendar->addTodo(added);
        QTRY_COMPARE(model.taskCount(), 1);
        calendar->deleteTodo(added);
        QTRY_COMPARE(model.taskCount(), 0);
    }

    void filtersByTag()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto groceries = task(u"Groceries"_s, mToday);
        groceries->setCategories({u"Errands"_s, u"home"_s});
        calendar->addTodo(groceries);
        auto bank = task(u"Bank"_s);
        bank->setCategories({u"errands"_s});
        calendar->addTodo(bank);
        auto report = task(u"Report"_s, mToday);
        report->setCategories({u"Work"_s});
        calendar->addTodo(report);
        calendar->addTodo(task(u"Untagged"_s));

        TaskModel model(calendar);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        model.setToday(mToday);
        // Sorted, and a tag written in another case is the same tag.
        QCOMPARE(model.tags(), (QStringList{u"Errands"_s, u"home"_s, u"Work"_s}));
        QCOMPARE(model.taskCount(), 4);

        QSignalSpy rebuilt(&model, &TaskModel::rebuilt);
        model.setTag(u"ERRANDS"_s);
        QCOMPARE(rebuilt.size(), 1);
        QCOMPARE(model.tag(), u"ERRANDS"_s);
        QCOMPARE(model.taskCount(), 2);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(titles(model, 0), QStringList{u"Groceries"_s});
        QCOMPARE(titles(model, 1), QStringList{u"Bank"_s});
        // The tags stay all the calendar's, so another can be chosen.
        QCOMPARE(model.tags().size(), 3);

        model.setTag(u"Nothing"_s);
        QCOMPARE(model.taskCount(), 0);
        QCOMPARE(model.rowCount(), 0);
        model.setTag(QString());
        QCOMPARE(model.taskCount(), 4);
        // Choosing the same tag again builds nothing.
        const qsizetype before = rebuilt.size();
        model.setTag(QString());
        QCOMPARE(rebuilt.size(), before);
    }

    void dueDatePickerStartsOnTheChosenDay()
    {
        TaskEditDialog dialog(task(u"Draft"_s, mToday, 9));
        dialog.setFirstDayOfWeek(Qt::Wednesday);
        QCOMPARE(dialog.findChild<QDateEdit *>(u"taskDue"_s)->calendarWidget()->firstDayOfWeek(), Qt::Wednesday);
    }

    void editDialogChangesACopy()
    {
        auto original = task(u"Draft"_s, mToday, 9);
        original->setDescription(u"Old notes"_s);
        TaskEditDialog dialog(original);
        QCOMPARE(dialog.findChild<QLineEdit *>(u"taskTitle"_s)->text(), u"Draft"_s);
        QVERIFY(dialog.findChild<QCheckBox *>(u"taskHasDue"_s)->isChecked());
        QCOMPARE(dialog.findChild<QComboBox *>(u"taskPriority"_s)->currentData().toInt(), 9);

        dialog.findChild<QLineEdit *>(u"taskTitle"_s)->setText(u"  Final  "_s);
        dialog.findChild<QDateEdit *>(u"taskDue"_s)->setDate(mToday.addDays(3));
        dialog.findChild<QComboBox *>(u"taskPriority"_s)->setCurrentIndex(1);
        dialog.findChild<QPlainTextEdit *>(u"taskNotes"_s)->setPlainText(u"New notes"_s);
        const KCalendarCore::Todo::Ptr edited = dialog.editedTodo();
        QCOMPARE(edited->summary(), u"Final"_s);
        QCOMPARE(edited->dtDue().date(), mToday.addDays(3));
        QCOMPARE(edited->priority(), 1);
        QCOMPARE(edited->description(), u"New notes"_s);
        QCOMPARE(edited->uid(), original->uid());
        // The task itself is unchanged until it is saved.
        QCOMPARE(original->summary(), u"Draft"_s);

        dialog.findChild<QCheckBox *>(u"taskHasDue"_s)->setChecked(false);
        QVERIFY(!dialog.editedTodo()->hasDueDate());
    }

    void editDialogSetsTagsAndAReminder()
    {
        auto original = task(u"Report"_s, mToday, 0);
        original->setCategories({u"work"_s});
        {
            TaskEditDialog dialog(original);
            auto tags = dialog.findChild<QLineEdit *>(u"taskTags"_s);
            auto reminder = dialog.findChild<QComboBox *>(u"taskReminder"_s);
            QCOMPARE(tags->text(), u"work"_s);
            QCOMPARE(reminder->currentData().toInt(), KMail::EventReminders::none);
            QVERIFY(reminder->isEnabled());

            tags->setText(u" work ,  home,, Work, errands run "_s);
            reminder->setCurrentIndex(reminder->findData(9 * 60 - 24 * 60));
            const KCalendarCore::Todo::Ptr edited = dialog.editedTodo();
            QCOMPARE(edited->categories(), (QStringList{u"work"_s, u"home"_s, u"errands run"_s}));
            QCOMPARE(edited->alarms().size(), 1);
            // The day and time of day; newer Qt gives an unset local time a one-second offset.
            QCOMPARE(edited->alarms().constFirst()->time().date(), mToday.addDays(-1));
            QCOMPARE(edited->alarms().constFirst()->time().time(), QTime(9, 0));
            original = edited;
        }
        {
            TaskEditDialog dialog(original);
            auto reminder = dialog.findChild<QComboBox *>(u"taskReminder"_s);
            QCOMPARE(reminder->currentData().toInt(), 9 * 60 - 24 * 60);
            // Without a due date there is no reminder.
            dialog.findChild<QCheckBox *>(u"taskHasDue"_s)->setChecked(false);
            QVERIFY(!reminder->isEnabled());
            QVERIFY(dialog.editedTodo()->alarms().isEmpty());
        }
        QCOMPARE(TaskEditDialog::tagsFromText(u", ,"_s), QStringList());
    }

    void editKeepsADueTime()
    {
        // Due at 14:30 in Tokyo, a zone other than this one.
        const QTimeZone tokyo("Asia/Tokyo");
        auto original = task(u"Call bank"_s);
        original->setDtDue(QDateTime(mToday, QTime(14, 30), tokyo), true);
        original->setAllDay(false);
        KMail::EventReminders::setOffset(original, -15);
        const QDateTime shown = original->dtDue().toTimeZone(QTimeZone::systemTimeZone());
        {
            TaskEditDialog dialog(original);
            QVERIFY(dialog.findChild<QCheckBox *>(u"taskHasTime"_s)->isChecked());
            QVERIFY(dialog.findChild<QTimeEdit *>(u"taskTime"_s)->isEnabled());
            QCOMPARE(dialog.findChild<QTimeEdit *>(u"taskTime"_s)->time(), shown.time());
            QCOMPARE(dialog.findChild<QDateEdit *>(u"taskDue"_s)->date(), shown.date());
            QCOMPARE(dialog.findChild<QComboBox *>(u"taskReminder"_s)->currentData().toInt(), -15);

            // Changing the title leaves the due time, its zone, and the reminder.
            dialog.findChild<QLineEdit *>(u"taskTitle"_s)->setText(u"Call the bank"_s);
            const KCalendarCore::Todo::Ptr edited = dialog.editedTodo();
            QCOMPARE(edited->summary(), u"Call the bank"_s);
            QVERIFY(!edited->allDay());
            QCOMPARE(edited->dtDue(), original->dtDue());
            QCOMPARE(edited->dtDue().timeZone(), tokyo);
            QCOMPARE(KMail::EventReminders::offsetOf(edited).value_or(-1), -15);
        }
        {
            // Another day keeps the time and the zone.
            TaskEditDialog dialog(original);
            auto date = dialog.findChild<QDateEdit *>(u"taskDue"_s);
            date->setDate(date->date().addDays(1));
            const KCalendarCore::Todo::Ptr edited = dialog.editedTodo();
            QVERIFY(!edited->allDay());
            QCOMPARE(edited->dtDue(), original->dtDue().addDays(1));
            QCOMPARE(edited->dtDue().timeZone(), tokyo);
        }
        {
            // Without the time, the task is due all day on the date shown.
            TaskEditDialog dialog(original);
            dialog.findChild<QCheckBox *>(u"taskHasTime"_s)->setChecked(false);
            QVERIFY(!dialog.findChild<QTimeEdit *>(u"taskTime"_s)->isEnabled());
            // 15 minutes before becomes 09:00 on the day.
            QCOMPARE(dialog.findChild<QComboBox *>(u"taskReminder"_s)->currentData().toInt(), 9 * 60);
            const KCalendarCore::Todo::Ptr edited = dialog.editedTodo();
            QVERIFY(edited->allDay());
            QCOMPARE(edited->dtDue().date(), shown.date());
            QCOMPARE(KMail::EventReminders::offsetOf(edited).value_or(-1), 9 * 60);
        }
    }

    void editAddsATime()
    {
        auto original = task(u"Report"_s, mToday, 5);
        KMail::EventReminders::setOffset(original, 9 * 60 - 24 * 60);
        TaskEditDialog dialog(original);
        auto hasTime = dialog.findChild<QCheckBox *>(u"taskHasTime"_s);
        auto time = dialog.findChild<QTimeEdit *>(u"taskTime"_s);
        auto reminder = dialog.findChild<QComboBox *>(u"taskReminder"_s);
        QVERIFY(!hasTime->isChecked());
        QVERIFY(!time->isEnabled());

        hasTime->setChecked(true);
        QVERIFY(time->isEnabled());
        time->setTime(QTime(16, 45));
        // The day before at 09:00 becomes a day before the due time.
        QCOMPARE(reminder->currentData().toInt(), -24 * 60);
        QCOMPARE(reminder->currentText(), KMail::EventReminders::describe(-24 * 60, false));
        KCalendarCore::Todo::Ptr edited = dialog.editedTodo();
        QVERIFY(!edited->allDay());
        QCOMPARE(edited->dtDue(), QDateTime(mToday, QTime(16, 45), QTimeZone::systemTimeZone()));
        QCOMPARE(KMail::EventReminders::offsetOf(edited).value_or(-1), -24 * 60);
        QCOMPARE(edited->priority(), 5);

        // At the due time, named for a task.
        reminder->setCurrentIndex(reminder->findData(0));
        QCOMPARE(reminder->currentText(), TaskEditDialog::describeReminder(0, false));
        QCOMPARE(KMail::EventReminders::offsetOf(dialog.editedTodo()).value_or(-1), 0);

        // Taking the time away again leaves the task as it was.
        reminder->setCurrentIndex(reminder->findData(-24 * 60));
        hasTime->setChecked(false);
        QCOMPARE(reminder->currentData().toInt(), 9 * 60 - 24 * 60);
        edited = dialog.editedTodo();
        QVERIFY(edited->allDay());
        QCOMPARE(edited->dtDue(), original->dtDue());
        QCOMPARE(KMail::EventReminders::offsetOf(edited).value_or(-1), 9 * 60 - 24 * 60);
    }

    void allDayStaysAllDay()
    {
        auto original = task(u"Rent"_s, mToday, 9);
        TaskEditDialog dialog(original);
        dialog.findChild<QLineEdit *>(u"taskTitle"_s)->setText(u"Pay rent"_s);
        dialog.findChild<QComboBox *>(u"taskPriority"_s)->setCurrentIndex(1);
        // A time typed but not chosen is not used.
        dialog.findChild<QTimeEdit *>(u"taskTime"_s)->setTime(QTime(7, 0));
        const KCalendarCore::Todo::Ptr edited = dialog.editedTodo();
        QVERIFY(edited->allDay());
        QCOMPARE(edited->dtDue(), original->dtDue());
        QCOMPARE(edited->dtDue().date(), mToday);
        QCOMPARE(edited->priority(), 1);
    }

    void showsTheDueTime()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto timed = task(u"Call"_s);
        timed->setDtDue(QDateTime(mToday, QTime(14, 30), QTimeZone::systemTimeZone()), true);
        timed->setAllDay(false);
        calendar->addTodo(timed);
        calendar->addTodo(task(u"Rent"_s, mToday));
        TaskModel model(calendar);
        model.setToday(mToday);
        QCOMPARE(titles(model, 0), (QStringList{u"Rent"_s, u"Call"_s}));
        const QString date = QLocale().toString(mToday, QLocale::ShortFormat);
        QCOMPARE(model.item(0)->child(0, TaskModel::DueColumn)->text(), date);
        QCOMPARE(model.item(0)->child(1, TaskModel::DueColumn)->text(), date + u", "_s + QLocale().toString(QTime(14, 30), QLocale::ShortFormat));
    }

    void rollsOverAtMidnight()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        calendar->addTodo(task(u"Pay rent"_s, mToday));
        calendar->addTodo(task(u"Plan party"_s, mToday.addDays(1)));
        calendar->addTodo(task(u"Someday"_s));
        TaskModel model(calendar);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);

        // Following the clock, the list is built again just after midnight.
        auto timer = model.findChild<QTimer *>(u"taskMidnightTimer"_s);
        QVERIFY(timer);
        QVERIFY(timer->isActive());
        QVERIFY(timer->interval() >= 1000);
        QVERIFY(timer->interval() <= 25 * 60 * 60 * 1000);
        QSignalSpy rebuilt(&model, &TaskModel::rebuilt);
        timer->start(0);
        QTRY_COMPARE(rebuilt.size(), 1);
        QCOMPARE(model.today(), QDate::currentDate());
        QVERIFY(timer->isActive());
        QVERIFY(timer->interval() >= 1000);

        // A fixed day stops following the clock.
        QSignalSpy changed(&model, &TaskModel::todayChanged);
        model.setToday(mToday);
        QVERIFY(!timer->isActive());
        changed.clear();
        model.setScope(TaskModel::DueToday);
        QCOMPARE(model.openCount(TaskModel::DueToday), 1);
        QCOMPARE(model.openCount(TaskModel::PastDue), 0);
        QCOMPARE(titles(model, 0), QStringList{u"Pay rent"_s});

        // The next day: today's task is overdue and tomorrow's is today's.
        model.setToday(mToday.addDays(1));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.at(0).at(0).toDate(), mToday.addDays(1));
        QCOMPARE(model.today(), mToday.addDays(1));
        QCOMPARE(model.openCount(TaskModel::DueToday), 2);
        QCOMPARE(model.openCount(TaskModel::PastDue), 1);
        QCOMPARE(model.rowCount(), 2);
        QCOMPARE(model.item(0)->data(TaskModel::GroupRole).toInt(), int(TaskModel::Overdue));
        QCOMPARE(titles(model, 0), QStringList{u"Pay rent"_s});
        QCOMPARE(titles(model, 1), QStringList{u"Plan party"_s});

        // Building again on the same day changes nothing.
        model.rebuild();
        QCOMPARE(changed.size(), 1);
    }
};

QTEST_MAIN(TaskModelTest)

#include "taskmodeltest.moc"
