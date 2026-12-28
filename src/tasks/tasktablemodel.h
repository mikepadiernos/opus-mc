/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Calendar>
#include <KCalendarCore/Todo>

#include <QAbstractTableModel>
#include <QDate>
#include <QTimer>

#include <functional>

namespace KMail
{
/**
 * The Tasks workspace's table (roadmap M06 item 7): one row per to-do of a
 * calendar, with a column for each field, the same tasks the list shows.
 * Each cell has a sort key, so dates, priorities, and progress sort by
 * value; the table follows the calendar as it changes.
 */
class TaskTableModel : public QAbstractTableModel, private KCalendarCore::Calendar::CalendarObserver
{
    Q_OBJECT
public:
    enum Column {
        TitleColumn,
        StatusColumn,
        DueColumn,
        StartColumn,
        PriorityColumn,
        ProgressColumn,
        TagsColumn,
        ListColumn,
        ColumnCount,
    };
    Q_ENUM(Column)

    enum Role {
        /** The task (KCalendarCore::Todo::Ptr), the same role as TaskModel's. */
        TodoRole = Qt::UserRole + 1,
        /** The value the column sorts by. */
        SortRole = Qt::UserRole + 10,
    };

    /** Names the list a to-do is in, such as its calendar's name. */
    using ListName = std::function<QString(const KCalendarCore::Todo::Ptr &)>;
    /** Whether a to-do's list lets it be changed. */
    using Writable = std::function<bool(const KCalendarCore::Todo::Ptr &)>;

    /** The status column's values for Qt::EditRole. */
    enum Status {
        NeedsAction,
        InProgress,
        Completed,
        Cancelled,
    };
    Q_ENUM(Status)

    explicit TaskTableModel(const KCalendarCore::Calendar::Ptr &calendar, const ListName &listName = {}, QObject *parent = nullptr);
    ~TaskTableModel() override;

    /** Lists only tasks with @p tag, ignoring case; empty lists every task. */
    void setTag(const QString &tag);
    /** Builds the rows again from the calendar. */
    void rebuild();
    /** Lets only the to-dos @p writable accepts be edited; every one when unset. */
    void setWritable(const Writable &writable);
    /** Lists only the to-dos @p filter accepts, such as a pinned view's (#564); every one when unset. */
    void setFilter(const Writable &filter);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex &index) const override;
    /**
     * Changes a copy of the row's to-do and emits todoEdited(); the row
     * shows the change once the calendar has it. Qt::EditRole takes the
     * title or the tags as text, the status as a Status, the due and start
     * dates as a QDate (invalid for none), and the priority and progress as
     * numbers.
     */
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;

    /** The status shown for @p todo: needs action, in progress, completed, or cancelled. */
    [[nodiscard]] static QString statusText(const KCalendarCore::Todo::Ptr &todo);
    /** Which of the shown statuses @p todo has. */
    [[nodiscard]] static Status statusOf(const KCalendarCore::Todo::Ptr &todo);
    /** Gives @p todo the status @p status; completing a repeating task moves it to its next occurrence. */
    static void setStatus(const KCalendarCore::Todo::Ptr &todo, Status status);

    /**
     * Returns the rows of @p model as CSV (RFC 4180): a header line, then one
     * line per row, with the @p columns in that order, as displayed.
     */
    [[nodiscard]] static QString toCsv(const QAbstractItemModel *model, const QList<int> &columns);

Q_SIGNALS:
    /** A cell was edited: @p changed is @p original with the change, to be saved. */
    void todoEdited(const KCalendarCore::Todo::Ptr &original, const KCalendarCore::Todo::Ptr &changed);

private:
    void calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar) override;

    KCalendarCore::Calendar::Ptr mCalendar;
    ListName mListName;
    Writable mWritable;
    Writable mFilter;
    QString mTag;
    KCalendarCore::Todo::List mTodos;
    QTimer mRebuildTimer;
};
} // namespace KMail
