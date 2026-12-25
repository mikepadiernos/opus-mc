/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../tasks/tasktablemodel.h"

#include <KCalendarCore/MemoryCalendar>

#include <QAbstractItemModelTester>
#include <QSortFilterProxyModel>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::TaskTableModel;

class TaskTableModelTest : public QObject
{
    Q_OBJECT
private:
    static KCalendarCore::Todo::Ptr task(const QString &summary, QDate due = {}, int priority = 0, int percent = 0)
    {
        KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
        todo->setSummary(summary);
        if (due.isValid()) {
            todo->setDtDue(due.startOfDay(), true);
            todo->setAllDay(true);
        }
        todo->setPriority(priority);
        todo->setPercentComplete(percent);
        return todo;
    }

    static QStringList column(const QAbstractItemModel &model, int column)
    {
        QStringList result;
        for (int row = 0; row < model.rowCount(); ++row) {
            result.append(model.index(row, column).data().toString());
        }
        return result;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

    void showsEveryFieldAndSortsByValue()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto report = task(u"Report"_s, QDate(2026, 12, 30), 1, 40);
        report->setCategories({u"work"_s, u"q4"_s});
        calendar->addTodo(report);
        calendar->addTodo(task(u"Bank"_s, QDate(2026, 12, 23), 9));
        auto done = task(u"Card"_s);
        done->setCompleted(QDateTime(QDate(2026, 12, 20), QTime(10, 0), QTimeZone::UTC));
        calendar->addTodo(done);
        calendar->addTodo(task(u"Someday"_s));

        TaskTableModel model(calendar, [](const KCalendarCore::Todo::Ptr &) {
            return u"Local Calendar"_s;
        });
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(model.columnCount(), int(TaskTableModel::ColumnCount));
        QCOMPARE(column(model, TaskTableModel::TitleColumn), (QStringList{u"Bank"_s, u"Card"_s, u"Report"_s, u"Someday"_s}));
        QCOMPARE(column(model, TaskTableModel::StatusColumn), (QStringList{u"Needs action"_s, u"Completed"_s, u"In progress"_s, u"Needs action"_s}));
        QCOMPARE(model.index(2, TaskTableModel::DueColumn).data().toString(), u"30/12/2026"_s);
        QCOMPARE(model.index(2, TaskTableModel::PriorityColumn).data().toString(), u"High"_s);
        QCOMPARE(model.index(0, TaskTableModel::PriorityColumn).data().toString(), u"Low"_s);
        QCOMPARE(model.index(2, TaskTableModel::ProgressColumn).data().toString(), u"40%"_s);
        QCOMPARE(model.index(2, TaskTableModel::TagsColumn).data().toString(), u"work and q4"_s);
        QCOMPARE(model.index(2, TaskTableModel::ListColumn).data().toString(), u"Local Calendar"_s);
        QCOMPARE(model.index(2, TaskTableModel::TitleColumn).data(TaskTableModel::TodoRole).value<KCalendarCore::Todo::Ptr>(), report);

        // Sorting by value, as the table does: priority high first, none last.
        QSortFilterProxyModel sorted;
        sorted.setSourceModel(&model);
        sorted.setSortRole(TaskTableModel::SortRole);
        sorted.sort(TaskTableModel::PriorityColumn, Qt::AscendingOrder);
        QCOMPARE(column(sorted, TaskTableModel::TitleColumn).first(2), (QStringList{u"Report"_s, u"Bank"_s}));
        sorted.sort(TaskTableModel::DueColumn, Qt::AscendingOrder);
        QCOMPARE(column(sorted, TaskTableModel::TitleColumn).mid(2), (QStringList{u"Bank"_s, u"Report"_s}));
        sorted.sort(TaskTableModel::StatusColumn, Qt::AscendingOrder);
        QCOMPARE(column(sorted, TaskTableModel::TitleColumn).constFirst(), u"Report"_s);
        QCOMPARE(column(sorted, TaskTableModel::TitleColumn).constLast(), u"Card"_s);

        // The tag filter and calendar changes.
        model.setTag(u"WORK"_s);
        QCOMPARE(model.rowCount(), 1);
        model.setTag(QString());
        calendar->addTodo(task(u"Added"_s));
        QTRY_COMPARE(model.rowCount(), 5);
    }

    void exportsCsv()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto quoted = task(u"Say \"hi\", then leave"_s);
        quoted->setCategories({u"home"_s});
        calendar->addTodo(quoted);
        calendar->addTodo(task(u"Plain"_s, QDate(2026, 12, 24)));
        TaskTableModel model(calendar);
        const QString csv = TaskTableModel::toCsv(&model, {TaskTableModel::TitleColumn, TaskTableModel::DueColumn, TaskTableModel::TagsColumn});
        QCOMPARE(csv, u"Task,Due,Tags\r\nPlain,24/12/2026,\r\n\"Say \"\"hi\"\", then leave\",,home\r\n"_s);
    }
};

QTEST_GUILESS_MAIN(TaskTableModelTest)
#include "tasktablemodeltest.moc"
