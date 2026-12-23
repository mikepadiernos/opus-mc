/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/ETMCalendar>

#include <QDate>
#include <QWidget>

class KMessageWidget;
class QLabel;
class QListWidget;
class QPushButton;
class QModelIndex;
class QStackedWidget;
class QTableView;
class QTextBrowser;
class QToolButton;
class QTreeView;

namespace Akonadi
{
class IncidenceChanger;
}

namespace KMail
{
class AgendaModel;
class CalendarSources;
class MonthModel;

/**
 * The Calendar area of the main window (roadmap M02, #299, #309, #318), from
 * the local copy Akonadi keeps, so it works offline.
 *
 * Calendars from every source are listed with a checkbox that shows or hides
 * them, and the choice is kept. Two views are offered, and the last one used
 * is kept: the agenda lists what comes up from today, and the month view
 * shows a month as a grid of weeks, with the chosen day's events listed
 * beside it. The chosen event's details are shown beside either view. New
 * Event, Edit, and Delete save through Akonadi, which sends the changes when
 * the account is online again.
 */
class CalendarWorkspace final : public QWidget
{
    Q_OBJECT
public:
    explicit CalendarWorkspace(QWidget *parent = nullptr);
    ~CalendarWorkspace() override;

    /** Moves keyboard focus to the calendar list, the workspace's primary column. */
    void focusPrimaryColumn();

    enum class View {
        Agenda,
        Month,
    };

    /**
     * Returns the details of an occurrence of @p incidence from @p start to
     * @p end as HTML: title, time, location, calendar, and description.
     */
    [[nodiscard]] static QString
    detailsHtml(const KCalendarCore::Incidence::Ptr &incidence, const QDateTime &start, const QDateTime &end, bool allDay, const QString &calendarName);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setView(View view);
    void showOccurrence(const QModelIndex &index);
    void showDetails(const KCalendarCore::Incidence::Ptr &incidence, const QDateTime &start, const QDateTime &end, bool allDay);
    void showMonth(QDate day);
    void showDay(QDate day);
    void showDayOccurrence(int row);
    void updateEmptyState();
    /** The calendars that take new events, in list order. */
    [[nodiscard]] Akonadi::Collection::List writableCalendars() const;
    [[nodiscard]] KCalendarCore::Incidence::Ptr currentIncidence() const;
    /** When the chosen occurrence starts, for a repeating event's occurrence. */
    [[nodiscard]] QDateTime currentOccurrenceStart() const;
    enum class Scope {
        Cancel,
        ThisOccurrence,
        AllOccurrences,
    };
    /** Asks whether a change to a repeating event is for the chosen occurrence or all of them (#332). */
    [[nodiscard]] Scope askScope(const QString &question, const QString &title);
    /** Deletes an occurrence that was changed on its own, and leaves its date out of the series. */
    void deleteException(const KCalendarCore::Incidence::Ptr &exception, const Akonadi::Item &item);
    void newEvent();
    void newEventOn(QDate day);
    void editEvent();
    void deleteEvent();
    void showError(const QString &message);

    const Akonadi::ETMCalendar::Ptr mCalendar;
    CalendarSources *mSources = nullptr;
    AgendaModel *mAgenda = nullptr;
    MonthModel *mMonth = nullptr;
    View mView = View::Agenda;
    QDate mChosenDay;
    QTreeView *const mCalendarView;
    QTreeView *const mAgendaView;
    QStackedWidget *const mAgendaStack;
    QLabel *const mEmptyLabel;
    QStackedWidget *const mViewStack;
    QWidget *const mMonthPage;
    QTableView *const mMonthView;
    QLabel *const mMonthLabel;
    QToolButton *const mAgendaButton;
    QToolButton *const mMonthButton;
    QLabel *const mDayLabel;
    QListWidget *const mDayList;
    QTextBrowser *const mDetails;
    Akonadi::IncidenceChanger *const mChanger;
    QPushButton *const mNewButton;
    QPushButton *const mEditButton;
    QPushButton *const mDeleteButton;
    KMessageWidget *const mMessage;
};
} // namespace KMail
