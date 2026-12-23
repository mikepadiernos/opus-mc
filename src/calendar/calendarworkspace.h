/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/ETMCalendar>

#include <QSet>
#include <QWidget>

class QLabel;
class QModelIndex;
class QStackedWidget;
class QTextBrowser;
class QTreeView;

namespace KMail
{
class AgendaModel;

/**
 * The Calendar area of the main window (roadmap M02, #299): read-only, from
 * the local copy Akonadi keeps, so it works offline.
 *
 * Calendars from every source are listed with a checkbox that shows or hides
 * them, and the choice is kept. The agenda lists what comes up from today,
 * and the selected event's details are shown beside it. It never changes an
 * event.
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
    void checkNewCalendars(const QModelIndex &parent, int first, int last);
    void saveHiddenCalendars();
    void showOccurrence(const QModelIndex &index);
    void updateEmptyState();

    const Akonadi::ETMCalendar::Ptr mCalendar;
    AgendaModel *mAgenda = nullptr;
    QTreeView *const mCalendarView;
    QTreeView *const mAgendaView;
    QStackedWidget *const mAgendaStack;
    QLabel *const mEmptyLabel;
    QTextBrowser *const mDetails;
    /** Calendars the user hid; every other calendar is shown. */
    QSet<Akonadi::Collection::Id> mHidden;
    bool mApplyingChecks = false;
};
} // namespace KMail
