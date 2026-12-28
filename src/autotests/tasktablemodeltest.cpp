/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../tasks/tasktablemodel.h"

#include <KCalendarCore/MemoryCalendar>

#include <QAbstractItemModelTester>
#include <QSignalSpy>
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

        // A pinned view's filter (#564), with the tag filter.
        model.setFilter([](const KCalendarCore::Todo::Ptr &todo) {
            return todo->hasDueDate();
        });
        QCOMPARE(model.rowCount(), 2);
        model.setTag(u"WORK"_s);
        QCOMPARE(model.rowCount(), 1);
        model.setTag(QString());
        model.setFilter({});
        QCOMPARE(model.rowCount(), 5);
    }

    void editsCells()
    {
        auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
        auto report = task(u"Report"_s, QDate(2026, 12, 30), 5, 40);
        report->setCategories({u"work"_s});
        calendar->addTodo(report);
        auto meeting = task(u"Meeting notes"_s);
        const QTimeZone zone = QTimeZone::systemTimeZone();
        meeting->setDtStart(QDateTime(QDate(2026, 12, 21), QTime(14, 30), zone));
        meeting->setDtDue(QDateTime(QDate(2026, 12, 22), QTime(16, 0), zone), true);
        meeting->setAllDay(false);
        calendar->addTodo(meeting);
        auto holidays = task(u"Holidays"_s);
        calendar->addTodo(holidays);

        TaskTableModel model(calendar);
        model.setWritable([holidays](const KCalendarCore::Todo::Ptr &todo) {
            return todo != holidays;
        });
        QSignalSpy edited(&model, &TaskTableModel::todoEdited);
        // Rows by title: Holidays, Meeting notes, Report.
        const auto cell = [&model](int row, int column) {
            return model.index(row, column);
        };
        const auto lastChange = [&edited]() {
            return edited.constLast().at(1).value<KCalendarCore::Todo::Ptr>();
        };

        // What the editors start with.
        QCOMPARE(cell(2, TaskTableModel::TitleColumn).data(Qt::EditRole).toString(), u"Report"_s);
        QCOMPARE(cell(2, TaskTableModel::StatusColumn).data(Qt::EditRole).toInt(), int(TaskTableModel::InProgress));
        QCOMPARE(cell(2, TaskTableModel::DueColumn).data(Qt::EditRole).toDate(), QDate(2026, 12, 30));
        QCOMPARE(cell(2, TaskTableModel::StartColumn).data(Qt::EditRole).toDate(), QDate());
        QCOMPARE(cell(2, TaskTableModel::PriorityColumn).data(Qt::EditRole).toInt(), 5);
        QCOMPARE(cell(2, TaskTableModel::ProgressColumn).data(Qt::EditRole).toInt(), 40);
        QCOMPARE(cell(2, TaskTableModel::TagsColumn).data(Qt::EditRole).toString(), u"work"_s);

        // A read-only list, the list column, and unchanged values are left alone.
        QVERIFY(!(model.flags(cell(0, TaskTableModel::TitleColumn)) & Qt::ItemIsEditable));
        QVERIFY(!model.setData(cell(0, TaskTableModel::TitleColumn), u"Trip"_s));
        QVERIFY(!(model.flags(cell(2, TaskTableModel::ListColumn)) & Qt::ItemIsEditable));
        QVERIFY(!model.setData(cell(2, TaskTableModel::TitleColumn), u" Report "_s));
        QVERIFY(!model.setData(cell(2, TaskTableModel::TitleColumn), u"  "_s));
        QVERIFY(!model.setData(cell(2, TaskTableModel::PriorityColumn), 12));
        QCOMPARE(edited.size(), 0);

        // Each change is to a copy, handed over to be saved.
        QVERIFY(model.setData(cell(2, TaskTableModel::TitleColumn), u"Year report"_s));
        QCOMPARE(edited.constLast().at(0).value<KCalendarCore::Todo::Ptr>(), report);
        QCOMPARE(lastChange()->summary(), u"Year report"_s);
        QCOMPARE(report->summary(), u"Report"_s);

        QVERIFY(model.setData(cell(2, TaskTableModel::StatusColumn), int(TaskTableModel::Completed)));
        QVERIFY(lastChange()->isCompleted());
        QVERIFY(model.setData(cell(2, TaskTableModel::StatusColumn), int(TaskTableModel::Cancelled)));
        QCOMPARE(lastChange()->status(), KCalendarCore::Incidence::StatusCanceled);
        QVERIFY(model.setData(cell(2, TaskTableModel::StatusColumn), int(TaskTableModel::NeedsAction)));
        QCOMPARE(lastChange()->percentComplete(), 0);
        QCOMPARE(TaskTableModel::statusText(lastChange()), u"Needs action"_s);

        QVERIFY(model.setData(cell(2, TaskTableModel::DueColumn), QDate(2027, 1, 8)));
        QCOMPARE(lastChange()->dtDue().date(), QDate(2027, 1, 8));
        QVERIFY(lastChange()->allDay());
        QVERIFY(model.setData(cell(2, TaskTableModel::DueColumn), QDate()));
        QVERIFY(!lastChange()->hasDueDate());
        QVERIFY(model.setData(cell(2, TaskTableModel::StartColumn), QDate(2026, 12, 28)));
        QCOMPARE(lastChange()->dtStart().date(), QDate(2026, 12, 28));

        // A timed task keeps its times.
        QVERIFY(model.setData(cell(1, TaskTableModel::DueColumn), QDate(2026, 12, 29)));
        QCOMPARE(lastChange()->dtDue(), QDateTime(QDate(2026, 12, 29), QTime(16, 0), zone));
        QVERIFY(!lastChange()->allDay());
        QVERIFY(model.setData(cell(1, TaskTableModel::StartColumn), QDate(2026, 12, 28)));
        QCOMPARE(lastChange()->dtStart(), QDateTime(QDate(2026, 12, 28), QTime(14, 30), zone));

        QVERIFY(model.setData(cell(2, TaskTableModel::PriorityColumn), 1));
        QCOMPARE(lastChange()->priority(), 1);
        QVERIFY(model.setData(cell(2, TaskTableModel::ProgressColumn), 70));
        QCOMPARE(lastChange()->percentComplete(), 70);
        QVERIFY(model.setData(cell(2, TaskTableModel::ProgressColumn), 100));
        QVERIFY(lastChange()->isCompleted());
        QVERIFY(model.setData(cell(2, TaskTableModel::TagsColumn), u" work, Q1 ,, q1, home"_s));
        QCOMPARE(lastChange()->categories(), (QStringList{u"work"_s, u"Q1"_s, u"home"_s}));
        QCOMPARE(edited.size(), 13);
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
