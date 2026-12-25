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

    explicit TaskTableModel(const KCalendarCore::Calendar::Ptr &calendar, const ListName &listName = {}, QObject *parent = nullptr);
    ~TaskTableModel() override;

    /** Lists only tasks with @p tag, ignoring case; empty lists every task. */
    void setTag(const QString &tag);
    /** Builds the rows again from the calendar. */
    void rebuild();

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    /** The status shown for @p todo: needs action, in progress, completed, or cancelled. */
    [[nodiscard]] static QString statusText(const KCalendarCore::Todo::Ptr &todo);

    /**
     * Returns the rows of @p model as CSV (RFC 4180): a header line, then one
     * line per row, with the @p columns in that order, as displayed.
     */
    [[nodiscard]] static QString toCsv(const QAbstractItemModel *model, const QList<int> &columns);

private:
    void calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar) override;

    KCalendarCore::Calendar::Ptr mCalendar;
    ListName mListName;
    QString mTag;
    KCalendarCore::Todo::List mTodos;
    QTimer mRebuildTimer;
};
} // namespace KMail
