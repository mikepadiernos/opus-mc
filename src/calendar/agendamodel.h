/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Calendar>

#include <QDate>
#include <QLocale>
#include <QStandardItemModel>
#include <QTimer>

#include <functional>

namespace KMail
{
/**
 * The Calendar workspace's agenda (roadmap M02 items 3 and 5, #299): the
 * events of a calendar from today on, grouped as Today, Tomorrow, This Week,
 * and Later. Recurring events appear once per occurrence, all-day events come
 * first in a day, and events that began earlier but go on today count for
 * Today. Times are shown in the system time zone.
 *
 * It reads a KCalendarCore calendar, such as the Akonadi calendar of the
 * workspace or an in-memory one in tests, and follows its changes.
 */
class AgendaModel : public QStandardItemModel, private KCalendarCore::Calendar::CalendarObserver
{
    Q_OBJECT
public:
    enum Group {
        Today,
        Tomorrow,
        ThisWeek,
        Later,
    };
    Q_ENUM(Group)

    enum Column {
        WhenColumn,
        WhatColumn,
        ColumnCount,
    };

    enum Role {
        /** The occurrence's start (QDateTime); for a group row, invalid. */
        StartRole = Qt::UserRole + 1,
        EndRole,
        /** The occurrence's incidence (KCalendarCore::Incidence::Ptr). */
        IncidenceRole,
        /** The group of a group row (int). */
        GroupRole,
        AllDayRole,
    };

    /** How many days from today the agenda covers. */
    static constexpr int defaultDays = 60;

    explicit AgendaModel(const KCalendarCore::Calendar::Ptr &calendar, QObject *parent = nullptr);
    ~AgendaModel() override;

    /** Uses @p today instead of the current date; tests set it. */
    void setToday(QDate today);
    [[nodiscard]] QDate today() const;
    void setDays(int days);
    /** Lists only the events @p filter accepts, such as those waiting for your answer (#578); every event when unset. */
    void setFilter(const std::function<bool(const KCalendarCore::Incidence::Ptr &)> &filter);
    [[nodiscard]] bool isFiltered() const;
    /** Ends This Week the day before @p day instead of the locale's first day of the week. */
    void setFirstDayOfWeek(Qt::DayOfWeek day);
    [[nodiscard]] Qt::DayOfWeek firstDayOfWeek() const;

    /**
     * Returns the group of an occurrence on @p date when the agenda starts on
     * @p today and weeks start on @p firstDayOfWeek, by default the locale's.
     */
    [[nodiscard]] static Group groupOf(QDate date, QDate today, Qt::DayOfWeek firstDayOfWeek = QLocale().firstDayOfWeek());
    [[nodiscard]] static QString groupName(Group group);

    /** Builds the agenda again from the calendar. */
    void rebuild();

    /** Returns how many occurrences the agenda lists. */
    [[nodiscard]] int occurrenceCount() const;
    /** Returns how many occurrences the agenda lists in @p group, such as today's for the pinned Today (#566). */
    [[nodiscard]] int occurrenceCount(Group group) const;

Q_SIGNALS:
    /** The agenda was built again and has its rows. */
    void rebuilt();

private:
    void calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar) override;
    void scheduleRebuild();
    void scheduleMidnight();

    KCalendarCore::Calendar::Ptr mCalendar;
    QDate mToday;
    bool mFixedToday = false;
    int mDays = defaultDays;
    std::function<bool(const KCalendarCore::Incidence::Ptr &)> mFilter;
    Qt::DayOfWeek mFirstDayOfWeek = QLocale().firstDayOfWeek();
    int mOccurrences = 0;
    QTimer mRebuildTimer;
    QTimer mMidnightTimer;
};
} // namespace KMail
