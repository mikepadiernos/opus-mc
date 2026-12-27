/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../tasks/taskboard.h"

#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::TaskBoard;

namespace
{
KCalendarCore::Todo::Ptr task(const QString &summary, int priority = 0, const QStringList &tags = {}, QDate due = {})
{
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    todo->setSummary(summary);
    todo->setPriority(priority);
    todo->setCategories(tags);
    if (due.isValid()) {
        todo->setDtDue(due.startOfDay(), true);
        todo->setAllDay(true);
    }
    return todo;
}

QStringList keys(const QList<Column> &columns)
{
    QStringList result;
    for (const Column &column : columns) {
        result.append(column.key);
    }
    return result;
}

QStringList titles(const Column &column)
{
    QStringList result;
    for (const auto &todo : column.todos) {
        result.append(todo->summary());
    }
    return result;
}
}

class TaskBoardTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void groupsByStatus()
    {
        auto started = task(u"Started"_s);
        started->setPercentComplete(30);
        auto done = task(u"Done"_s);
        done->setCompleted(QDateTime(QDate(2026, 12, 20), QTime(9, 0), QTimeZone::UTC));
        auto dropped = task(u"Dropped"_s);
        dropped->setStatus(KCalendarCore::Incidence::StatusCanceled);
        // Due first, earliest first; then by priority and title.
        const KCalendarCore::Todo::List todos{task(u"Later"_s, 0, {}, QDate(2027, 1, 5)),
                                              task(u"Plain"_s),
                                              task(u"Soon"_s, 0, {}, QDate(2026, 12, 28)),
                                              task(u"Urgent"_s, 1),
                                              started,
                                              done,
                                              dropped};
        const QList<Column> board = columns(todos, Grouping::Status);
        QCOMPARE(keys(board), (QStringList{u"needsaction"_s, u"inprogress"_s, u"completed"_s, u"cancelled"_s}));
        QCOMPARE(titles(board.at(0)), (QStringList{u"Soon"_s, u"Later"_s, u"Urgent"_s, u"Plain"_s}));
        QCOMPARE(titles(board.at(1)), QStringList{u"Started"_s});
        QCOMPARE(titles(board.at(2)), QStringList{u"Done"_s});
        QCOMPARE(titles(board.at(3)), QStringList{u"Dropped"_s});
        QVERIFY(!board.at(0).title.isEmpty());
    }

    void groupsByPriority()
    {
        const KCalendarCore::Todo::List todos{task(u"A"_s, 1), task(u"B"_s, 3), task(u"C"_s, 5), task(u"D"_s, 7), task(u"E"_s)};
        const QList<Column> board = columns(todos, Grouping::Priority);
        QCOMPARE(keys(board), (QStringList{u"high"_s, u"medium"_s, u"low"_s, u"none"_s}));
        QCOMPARE(titles(board.at(0)), (QStringList{u"A"_s, u"B"_s}));
        QCOMPARE(titles(board.at(1)), QStringList{u"C"_s});
        QCOMPARE(titles(board.at(2)), QStringList{u"D"_s});
        QCOMPARE(titles(board.at(3)), QStringList{u"E"_s});
        // Empty columns are still there to move tasks to.
        QCOMPARE(columns({}, Grouping::Priority).size(), 4);
    }

    void groupsByTag()
    {
        const KCalendarCore::Todo::List todos{task(u"Report"_s, 0, {u"work"_s, u"Home"_s}), task(u"Bank"_s, 0, {u"home"_s}), task(u"Loose"_s)};
        const QList<Column> board = columns(todos, Grouping::Tag);
        // Tags compared ignoring case and as first spelled; "No Tag" last.
        QCOMPARE(keys(board), (QStringList{u"Home"_s, u"work"_s, QString()}));
        QCOMPARE(titles(board.at(0)), (QStringList{u"Bank"_s, u"Report"_s}));
        QCOMPARE(titles(board.at(1)), QStringList{u"Report"_s});
        QCOMPARE(titles(board.at(2)), QStringList{u"Loose"_s});
        QCOMPARE(columns({}, Grouping::Tag).size(), 1);
    }

    void movesChangeTheField()
    {
        auto todo = task(u"Report"_s, 5, {u"work"_s, u"q4"_s});

        QVERIFY(!moved(todo, Grouping::Status, u"needsaction"_s, u"needsaction"_s));
        auto changed = moved(todo, Grouping::Status, u"needsaction"_s, u"completed"_s);
        QVERIFY(changed);
        QVERIFY(changed->isCompleted());
        QVERIFY(!todo->isCompleted());
        changed = moved(todo, Grouping::Status, u"needsaction"_s, u"inprogress"_s);
        QCOMPARE(changed->status(), KCalendarCore::Incidence::StatusInProcess);
        QVERIFY(!moved(todo, Grouping::Status, u"needsaction"_s, u"elsewhere"_s));

        QVERIFY(!moved(todo, Grouping::Priority, u"medium"_s, u"medium"_s));
        QCOMPARE(moved(todo, Grouping::Priority, u"medium"_s, u"high"_s)->priority(), 1);
        QCOMPARE(moved(todo, Grouping::Priority, u"medium"_s, u"none"_s)->priority(), 0);

        // Between tags: the one tag is replaced and the others kept.
        QCOMPARE(moved(todo, Grouping::Tag, u"work"_s, u"home"_s)->categories(), (QStringList{u"q4"_s, u"home"_s}));
        QCOMPARE(moved(todo, Grouping::Tag, u"work"_s, u"Q4"_s)->categories(), QStringList{u"q4"_s});
        QVERIFY(!moved(todo, Grouping::Tag, u"work"_s, u"WORK"_s));
        QCOMPARE(moved(todo, Grouping::Tag, u"work"_s, QString())->categories(), QStringList());
        QCOMPARE(moved(task(u"Loose"_s), Grouping::Tag, QString(), u"home"_s)->categories(), QStringList{u"home"_s});
        QVERIFY(!moved(task(u"Loose"_s), Grouping::Tag, QString(), QString()));
    }

    void namesGroupings()
    {
        for (const Grouping grouping : {Grouping::Status, Grouping::Priority, Grouping::Tag}) {
            QCOMPARE(groupingNamed(groupingName(grouping)), grouping);
        }
        QCOMPARE(groupingNamed(u"unknown"_s), Grouping::Status);
    }
};

QTEST_GUILESS_MAIN(TaskBoardTest)
#include "taskboardtest.moc"
