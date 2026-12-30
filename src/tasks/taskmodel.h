/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Calendar>
#include <KCalendarCore/Todo>

#include <QDate>
#include <QStandardItemModel>
#include <QTimer>

namespace KMail
{
/**
 * The Tasks workspace's list (roadmap M06 item 2, #303): the to-dos of a
 * calendar grouped as Overdue, Today, Upcoming, No Due Date, and Completed.
 * Open tasks sort by due date, then priority; completed ones by when they were
 * completed, newest first. A task's check box asks to complete or reopen it
 * through completionRequested(); the list changes once the calendar does.
 * Just after midnight the list is built again for the new day (#603).
 */
class TaskModel : public QStandardItemModel, private KCalendarCore::Calendar::CalendarObserver
{
    Q_OBJECT
public:
    /** The pinned views above the task lists (#564). */
    enum Scope {
        /** Every task. */
        AllTasks,
        /** Open tasks due today or earlier. */
        DueToday,
        /** Open tasks due before today. */
        PastDue,
        /** Open tasks with a due date. */
        Scheduled,
    };
    Q_ENUM(Scope)

    enum Group {
        Overdue,
        Today,
        Upcoming,
        NoDueDate,
        Completed,
    };
    Q_ENUM(Group)

    enum Column {
        TitleColumn,
        DueColumn,
        ColumnCount,
    };

    enum Role {
        /** The task (KCalendarCore::Todo::Ptr). */
        TodoRole = Qt::UserRole + 1,
        /** The group of a group row (int). */
        GroupRole,
    };

    explicit TaskModel(const KCalendarCore::Calendar::Ptr &calendar, QObject *parent = nullptr);
    ~TaskModel() override;

    /** Uses @p today instead of the current date, and stops following the clock; tests set it. */
    void setToday(QDate today);

    /** Returns the group of @p todo when the list is built on @p today. */
    [[nodiscard]] static Group groupOf(const KCalendarCore::Todo::Ptr &todo, QDate today);
    [[nodiscard]] static QString groupName(Group group);

    /** Builds the list again from the calendar. */
    void rebuild();

    /** The tasks listed, after the tag filter. */
    [[nodiscard]] int taskCount() const;

    /** Returns whether @p todo belongs in @p scope on @p today. */
    [[nodiscard]] static bool inScope(const KCalendarCore::Todo::Ptr &todo, Scope scope, QDate today);
    /** Lists only the tasks in @p scope, with the tag filter. */
    void setScope(Scope scope);
    [[nodiscard]] Scope scope() const;
    /** The open tasks in @p scope, whatever the filters, for its count. */
    [[nodiscard]] int openCount(Scope scope) const;
    /** The date the scopes and groups are reckoned from. */
    [[nodiscard]] QDate today() const;

    /** Lists only tasks with @p tag, ignoring case (#459); empty lists every task. */
    void setTag(const QString &tag);
    [[nodiscard]] QString tag() const;
    /** Every tag of the calendar's tasks, whatever the filter, sorted and without repeats that differ only in case. */
    [[nodiscard]] QStringList tags() const;

    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

Q_SIGNALS:
    /** The user checked or unchecked @p todo's box. */
    void completionRequested(const KCalendarCore::Todo::Ptr &todo, bool completed);
    /** The list was built again and has its rows. */
    void rebuilt();
    /**
     * The day the scopes and groups are reckoned from changed, after midnight
     * or through setToday(); emitted before the list is built for @p today.
     */
    void todayChanged(QDate today);

private:
    void calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar) override;
    void scheduleMidnight();

    KCalendarCore::Calendar::Ptr mCalendar;
    QDate mToday;
    /** The day the list was last built for. */
    QDate mBuiltToday;
    QString mTag;
    Scope mScope = AllTasks;
    bool mFixedToday = false;
    int mTasks = 0;
    QTimer mRebuildTimer;
    /** Fires just after midnight; a child named taskMidnightTimer, so tests can find it. */
    QTimer *const mMidnightTimer;
};
} // namespace KMail
