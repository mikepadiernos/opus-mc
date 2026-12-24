/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Calendar>

#include <QDate>
#include <QHash>
#include <QList>
#include <QTimer>
#include <QWidget>

class QCalendarWidget;
class QLabel;

namespace KMail
{
/**
 * A year of a calendar as twelve months (#372). Days with events are bold
 * and underlined, so color is never the only sign, and their tooltip says how
 * many events they have. Choosing a day reports it, so the workspace can open
 * it in a closer view. Weeks start on the chosen first day of the week. It
 * follows the calendar's changes.
 */
class YearView : public QWidget, private KCalendarCore::Calendar::CalendarObserver
{
    Q_OBJECT
public:
    explicit YearView(const KCalendarCore::Calendar::Ptr &calendar, QWidget *parent = nullptr);
    ~YearView() override;

    /** Returns how many events happen on each day of @p year that has any; an event lasting several days counts on each. */
    [[nodiscard]] static QHash<QDate, int> eventCounts(const KCalendarCore::Calendar::Ptr &calendar, int year);

    void setYear(int year);
    [[nodiscard]] int year() const;
    void setFirstDayOfWeek(Qt::DayOfWeek day);
    /** Marks @p today; tests set it. */
    void setToday(QDate today);
    /** Moves the keyboard to @p date's month and selects it, without reporting it. */
    void selectDate(QDate date);
    [[nodiscard]] int eventCount(QDate date) const;
    /** Returns the calendar of @p month, 1 to 12. */
    [[nodiscard]] QCalendarWidget *monthCalendar(int month) const;

Q_SIGNALS:
    /** The user chose @p date, by clicking it or pressing Enter. */
    void dateChosen(QDate date);

private:
    void refresh();
    void calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence) override;
    void calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar) override;

    KCalendarCore::Calendar::Ptr mCalendar;
    QList<QCalendarWidget *> mMonths;
    QList<QLabel *> mMonthLabels;
    QHash<QDate, int> mCounts;
    int mYear;
    QDate mToday;
    QTimer mRefreshTimer;
};
} // namespace KMail
