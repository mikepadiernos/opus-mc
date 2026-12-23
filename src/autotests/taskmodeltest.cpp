/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../tasks/taskmodel.h"
#include "../tasks/taskeditdialog.h"

#include <KCalendarCore/MemoryCalendar>

#include <QAbstractItemModelTester>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QSignalSpy>
#include <QTest>
#include <QTimeZone>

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
            todo->setDtDue(QDateTime(due, QTime()), true);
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
};

QTEST_MAIN(TaskModelTest)

#include "taskmodeltest.moc"
