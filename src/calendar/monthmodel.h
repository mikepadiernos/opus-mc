/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Calendar>

#include <QAbstractTableModel>
#include <QDate>
#include <QHash>
#include <QLocale>
#include <QTimer>

namespace KMail
{
/**
 * A month of a calendar as a grid of six weeks (#318), a single week (#337),
 * its working days, a chosen number of days, or a chosen number of weeks
 * (#372). Weeks start on the first day of the week, the locale's unless set.
 * Each day lists its events: all-day ones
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

    /** How many weeks a month grid shows. */
    static constexpr int weeks = 6;

    /** What the grid shows around the chosen day. */
    enum class Span {
        /** The six weeks around its month. */
        Month,
        /** Its week. */
        Week,
        /** The working days of its week, in a row. */
        WorkWeek,
        /** A number of days in a row, from the chosen day. */
        Days,
        /** A number of weeks, from its week. */
        Weeks,
    };

    /** The shortest and longest custom spans. */
    static constexpr int minimumDays = 2;
    static constexpr int maximumDays = 14;
    static constexpr int minimumWeeks = 2;
    static constexpr int maximumWeeks = 6;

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

    /** Shows the month, or with the Week span the week, that contains @p day. */
    void setMonth(QDate day);
    [[nodiscard]] QDate month() const;
    void setSpan(Span span);
    [[nodiscard]] Span span() const;
    /** The first and last day of the grid. */
    [[nodiscard]] QDate firstDay() const;
    [[nodiscard]] QDate lastDay() const;
    /** Uses @p today instead of the current date; tests set it. */
    void setToday(QDate today);
    /** Starts weeks on @p day instead of the locale's first day of the week. */
    void setFirstDayOfWeek(Qt::DayOfWeek day);
    [[nodiscard]] Qt::DayOfWeek firstDayOfWeek() const;
    /** Sets the working days the WorkWeek span shows; by default the locale's. An empty list keeps them. */
    void setWorkDays(const QList<Qt::DayOfWeek> &days);
    [[nodiscard]] QList<Qt::DayOfWeek> workDays() const;
    /** Sets how many days the Days span shows, or weeks the Weeks span shows; clamped to their limits. */
    void setCustomDays(int days);
    [[nodiscard]] int customDays() const;
    void setCustomWeeks(int weeks);
    [[nodiscard]] int customWeeks() const;

    /** Returns the first day of the grid for the month of @p day. */
    [[nodiscard]] static QDate gridStart(QDate day, Qt::DayOfWeek firstDayOfWeek);
    /** Returns the first day of the week that contains @p day. */
    [[nodiscard]] static QDate weekStart(QDate day, Qt::DayOfWeek firstDayOfWeek);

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
    /** Whether the span shows whole weeks under the weekday names. */
    [[nodiscard]] bool showsWeeks() const;

    QDate mMonth;
    QDate mDay;
    Span mSpan = Span::Month;
    QDate mStart;
    /** The days shown, row by row. */
    QList<QDate> mDates;
    int mColumns = 7;
    Qt::DayOfWeek mFirstDayOfWeek = QLocale().firstDayOfWeek();
    QList<Qt::DayOfWeek> mWorkDays = QLocale().weekdays();
    int mCustomDays = 3;
    int mCustomWeeks = 2;
    QDate mToday;
    QHash<QDate, QList<Entry>> mEntries;
    QTimer mRebuildTimer;
};
} // namespace KMail
