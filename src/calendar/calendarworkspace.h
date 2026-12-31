/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/ETMCalendar>
#include <Akonadi/Item>
#include <KCalendarCore/Attendee>
#include <KCalendarCore/Event>
#include <KCalendarCore/Person>

#include <QDate>
#include <QHash>
#include <QSet>
#include <QUrl>
#include <QWidget>

class KMessageWidget;
class QLabel;
class QMenu;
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
class PinnedViews;
class CalendarSources;
class MonthModel;
class CalendarSubscription;
class FolderAccordion;
class DayView;
class EventEditDialog;
class YearView;
namespace EventRights
{
enum class Action;
}

/**
 * The Calendar area of the main window (roadmap M02, #299, #309, #318), from
 * the local copy Akonadi keeps, so it works offline.
 *
 * Calendars from every source are listed with a checkbox that shows or hides
 * them, and the choice is kept. Two views are offered, and the last one used
 * is kept: the agenda lists what comes up from today, and the month and
 * week views show a month as a grid of weeks or one week as a row of days,
 * with the chosen day's events listed beside it. The chosen event's details are shown beside either view. New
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
        /** One day hour by hour (#372). */
        Day,
        Month,
        /** A week of days in a row (#337). */
        Week,
        /** The working days of a week (#372). */
        WorkWeek,
        /** A chosen number of days or weeks (#372). */
        Custom,
        /** Twelve months that mark the days with events (#372). */
        Year,
    };

    /**
     * Returns the first day of the week for the setting @p setting: 1 for
     * Monday through 7 for Sunday, or 0 for the locale's.
     */
    [[nodiscard]] static Qt::DayOfWeek firstDayOfWeek(int setting);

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
    /** Fills the view options menu: the first day of the week and the custom view's length. */
    void fillViewOptions(QMenu *menu);
    /** Applies the first day of the week setting @p setting (0 for the locale's) to every view, and keeps it. */
    void setFirstDayOfWeekSetting(int setting);
    /** Sets the custom view to @p count days, or weeks when @p weeks, and keeps it. */
    void setCustomLength(int count, bool weeks);
    void showOccurrence(const QModelIndex &index);
    void showDetails(const KCalendarCore::Incidence::Ptr &incidence, const QDateTime &start, const QDateTime &end, bool allDay);
    /** Shows the month, or in the week view the week, of @p day. */
    void showMonth(QDate day);
    /** Moves the month or week view a month or week forward (1) or back (-1). */
    void stepPeriod(int direction);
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
    /** Why the calendar of @p incidence does not take @p action, or empty when it does (#602). */
    [[nodiscard]] QString refusalFor(const KCalendarCore::Incidence::Ptr &incidence, EventRights::Action action) const;
    /** An event saved from the dialog, kept until Akonadi has it (#602). */
    struct Unsaved {
        KCalendarCore::Event::Ptr event;
        /** The stored event it changes, or -1 when it was added. */
        Akonadi::Item::Id item = -1;
        Akonadi::Collection calendar;
    };
    /**
     * Saves @p edited from the dialog: as a change to @p item, stored as
     * @p original, or added to @p calendar when @p item is not valid.
     */
    void saveEdited(const KCalendarCore::Event::Ptr &edited,
                    Akonadi::Item item,
                    const Akonadi::Collection &calendar,
                    const KCalendarCore::Incidence::Ptr &original = KCalendarCore::Incidence::Ptr());
    /** Shows @p message for a save that failed, with Edit Again when its values are kept (#602). */
    void offerEditAgain(const Unsaved &unsaved, const QString &message);
    /** Opens the dialog again with the values of the save that failed last. */
    void editAgain();
    void showError(const QString &message);
    void showNotice(const QString &message);
    /** Shows @p message with Undo for the last change (#523). */
    void showUndo(const QString &message);
    /** Saves an occurrence moved or resized in the hour grid, asking first for a repeating event (#523). */
    void retimeOccurrence(QDate day, int index, const QDateTime &start, const QDateTime &end);
    /** Adds an event typed over empty hours in the grid (#523). */
    void addTypedEvent(const QDateTime &start, const QDateTime &end, const QString &title);
    /** Opens today in the Day view. */
    void goToToday();
    /** Shows today in the Day view, leaving keyboard focus where it is. */
    void showToday();
    /** Chooses the pinned view that matches the view shown (#566). */
    void updatePinned();
    /** Counts the pinned views' events again. */
    void updatePinnedCounts();
    /** Shows the agenda of every event, or only those waiting for your answer (#578). */
    void showAgenda(bool invitationsOnly);
    /** Saves @p answer as your answer to the chosen event's invitation (#578). */
    void answerInvitation(KCalendarCore::Attendee::PartStat answer);
    /** Your addresses, from your identities, for invitations. */
    [[nodiscard]] static QStringList yourEmails();
    /** Your identities' names and addresses, the default one first, to organize events that invite people (#454). */
    [[nodiscard]] static KCalendarCore::Person::List yourIdentities();
    /** Prepares @p dialog for an event in @p calendar: your identities, and the first day of the week. */
    void prepareEventDialog(EventEditDialog *dialog, const Akonadi::Collection &calendar = {}) const;
    /** Asks for a published calendar's address, checks it, and subscribes to it. */
    void subscribeToCalendar();
    /** Offers to update or remove the subscription under @p position in the calendar list. */
    void showCalendarMenu(const QPoint &position);
    /** Lists the hidden calendars and accounts in @p menu, each to show again. */
    void fillHiddenMenu(QMenu *menu);
    /** The account's name, as the Accounts window shows it. */
    [[nodiscard]] static QString accountDisplayName(const QString &resource);
    /** The resources of the calendars subscribed to from here. */
    [[nodiscard]] QStringList subscriptions() const;
    /** Adds the events of an iCalendar file that a calendar does not have yet (#511). */
    void importIcs();
    /** Saves the chosen calendar's events, or every calendar's, as an iCalendar file (#511). */
    void exportIcs();
    /** Reports an import once the last of its events is added, or could not be. */
    void finishImportStep(int changeId, bool added);

    const Akonadi::ETMCalendar::Ptr mCalendar;
    CalendarSources *mSources = nullptr;
    AgendaModel *mAgenda = nullptr;
    MonthModel *mMonth = nullptr;
    View mView = View::Agenda;
    QDate mChosenDay;
    /** Today and Upcoming above the calendars (#566). */
    PinnedViews *mPinned = nullptr;
    /** Accept, Maybe, and Decline for an event you are invited to (#578). */
    QPushButton *mAcceptButton = nullptr;
    QPushButton *mMaybeButton = nullptr;
    QPushButton *mDeclineButton = nullptr;
    QTreeView *const mCalendarView;
    /** The calendar list in its column, with the accordion's headers (#556). */
    QWidget *mCalendarColumn = nullptr;
    FolderAccordion *mAccordion = nullptr;
    QAction *mAccordionAction = nullptr;
    QTreeView *const mAgendaView;
    QStackedWidget *const mAgendaStack;
    QLabel *const mEmptyLabel;
    QStackedWidget *const mViewStack;
    QWidget *const mMonthPage;
    QTableView *const mMonthView;
    QLabel *const mMonthLabel;
    QToolButton *const mAgendaButton;
    QToolButton *const mMonthButton;
    QToolButton *mWeekButton = nullptr;
    QToolButton *mWorkWeekButton = nullptr;
    QToolButton *mYearButton = nullptr;
    QToolButton *mDayButton = nullptr;
    /** The hour grid's page: the Day view, and the Week and Work Week views (#453). */
    QWidget *mDayPage = nullptr;
    DayView *mDayView = nullptr;
    QLabel *mDayPageLabel = nullptr;
    QToolButton *mDayPrevious = nullptr;
    QToolButton *mDayNext = nullptr;
    /** Opens the dialog for a new event starting at @p start. */
    void newEventAt(const QDateTime &start);
    QWidget *mYearPage = nullptr;
    YearView *mYearView = nullptr;
    QLabel *mYearLabel = nullptr;
    /** Shows the year of @p day in the year view, and moves its keyboard there. */
    void showYear(QDate day);
    QToolButton *mCustomButton = nullptr;
    /** Whether the custom view counts weeks rather than days. */
    bool mCustomWeeks = false;
    int mFirstDaySetting = 0;
    QToolButton *mPreviousButton = nullptr;
    QToolButton *mNextButton = nullptr;
    QLabel *const mDayLabel;
    QListWidget *const mDayList;
    QTextBrowser *const mDetails;
    Akonadi::IncidenceChanger *const mChanger;
    QPushButton *const mNewButton;
    QPushButton *const mEditButton;
    QPushButton *const mDeleteButton;
    /** Opens the chosen event's online meeting (#357), shown while it has one. */
    QPushButton *mJoinButton = nullptr;
    QUrl mMeeting;
    KMessageWidget *const mMessage;
    struct Import {
        QSet<int> pending;
        int added = 0;
        int failed = 0;
        int alreadyThere = 0;
        int leftOut = 0;
        QString calendarName;
    };
    Import mImport;
    QAction *mUndoAction = nullptr;
    /** The dialog's saves Akonadi has not finished, by change. */
    QHash<int, Unsaved> mSaving;
    /** The save that failed last, offered by Edit Again. */
    Unsaved mFailed;
    QAction *mEditAgainAction = nullptr;
    /** Opens today in Day; shown in the views of several days. */
    QToolButton *mTodayButton = nullptr;
    CalendarSubscription *mSubscription = nullptr;
    /** Events found when a calendar to subscribe to was checked. */
    int mSubscribedEvents = 0;
    int mSubscribedMinutes = 60;
    QString mSubscribedName;
};
} // namespace KMail
