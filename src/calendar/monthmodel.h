/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Calendar>

#include <QAbstractTableModel>
#include <QDate>
#include <QHash>
#include <QTimer>

namespace KMail
{
/**
 * A month of a calendar as a grid of six weeks (#318), starting on the
 * locale's first day of the week. Each day lists its events: all-day ones
 * first, then by start. Repeating events appear on each day they happen, and
 * events that last several days on each of those days. It follows the
 * calendar's changes.
 */
class MonthModel : public QAbstractTableModel, private KCalendarCore::Calendar::CalendarObserver
{
    Q_OBJECT
public:
    enum Role {
        DateRole = Qt::UserRole + 1,
        /** Whether the day belongs to the month shown (bool). */
        InMonthRole,
        IsTodayRole,
        /** The day's event lines, such as "09:00 Standup" (QStringList). */
        EventLinesRole,
    };

    static constexpr int weeks = 6;

    /** An event as it happens on a day of the grid. */
    struct Occurrence {
        KCalendarCore::Incidence::Ptr incidence;
        /** When this occurrence starts and ends, which for repeating events differs from the event's own. */
        QDateTime start;
        QDateTime end;
        /** Whether the event itself lasts whole days. */
        bool allDay = false;
    };

    explicit MonthModel(const KCalendarCore::Calendar::Ptr &calendar, QObject *parent = nullptr);
    ~MonthModel() override;

    /** Shows the month that contains @p day. */
    void setMonth(QDate day);
    [[nodiscard]] QDate month() const;
    /** Uses @p today instead of the current date; tests set it. */
    void setToday(QDate today);

    /** Returns the first day of the grid for the month of @p day. */
    [[nodiscard]] static QDate gridStart(QDate day, Qt::DayOfWeek firstDayOfWeek);

    /** Returns the events of @p date, in the order the grid lists them. */
    [[nodiscard]] KCalendarCore::Incidence::List eventsOn(QDate date) const;
    /** Returns the occurrences on @p date, in the order the grid lists them. */
    [[nodiscard]] QList<Occurrence> occurrencesOn(QDate date) const;
    [[nodiscard]] QModelIndex indexOf(QDate date) const;

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    struct Entry {
        Occurrence occurrence;
        /** Whether the day lists it among the whole-day events, before the timed ones. */
        bool allDay = false;
        QString line;
    };

    void rebuild();
    [[nodiscard]] QDate dateAt(const QModelIndex &index) const;
    void calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar) override;

    KCalendarCore::Calendar::Ptr mCalendar;
    QDate mMonth;
    QDate mStart;
    QDate mToday;
    QHash<QDate, QList<Entry>> mEntries;
    QTimer mRebuildTimer;
};
} // namespace KMail
