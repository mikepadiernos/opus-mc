/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/ETMCalendar>

#include <QWidget>

class KMessageWidget;
class QLabel;
class QPushButton;
class QModelIndex;
class QStackedWidget;
class QTextBrowser;
class QTreeView;

namespace Akonadi
{
class IncidenceChanger;
}

namespace KMail
{
class AgendaModel;
class CalendarSources;

/**
 * The Calendar area of the main window (roadmap M02, #299, #309), from the
 * local copy Akonadi keeps, so it works offline.
 *
 * Calendars from every source are listed with a checkbox that shows or hides
 * them, and the choice is kept. The agenda lists what comes up from today,
 * and the selected event's details are shown beside it. New Event, Edit, and
 * Delete save through Akonadi, which sends the changes when the account is
 * online again.
 */
class CalendarWorkspace final : public QWidget
{
    Q_OBJECT
public:
    explicit CalendarWorkspace(QWidget *parent = nullptr);
    ~CalendarWorkspace() override;

    /** Moves keyboard focus to the calendar list, the workspace's primary column. */
    void focusPrimaryColumn();

    /** Returns the details of @p incidence as HTML: title, time, location, calendar, and description. */
    [[nodiscard]] static QString detailsHtml(const QModelIndex &occurrence, const QString &calendarName);

private:
    void showOccurrence(const QModelIndex &index);
    void updateEmptyState();
    /** The calendars that take new events, in list order. */
    [[nodiscard]] Akonadi::Collection::List writableCalendars() const;
    [[nodiscard]] KCalendarCore::Incidence::Ptr currentIncidence() const;
    void newEvent();
    void editEvent();
    void deleteEvent();
    void showError(const QString &message);

    const Akonadi::ETMCalendar::Ptr mCalendar;
    CalendarSources *mSources = nullptr;
    AgendaModel *mAgenda = nullptr;
    QTreeView *const mCalendarView;
    QTreeView *const mAgendaView;
    QStackedWidget *const mAgendaStack;
    QLabel *const mEmptyLabel;
    QTextBrowser *const mDetails;
    Akonadi::IncidenceChanger *const mChanger;
    QPushButton *const mNewButton;
    QPushButton *const mEditButton;
    QPushButton *const mDeleteButton;
    KMessageWidget *const mMessage;
};
} // namespace KMail
