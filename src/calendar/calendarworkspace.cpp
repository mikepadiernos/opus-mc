/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendarworkspace.h"
#include "accounts/localsources.h"
#include "agendamodel.h"
#include "calendarsources.h"
#include "calendarsubscription.h"
#include "dayview.h"
#include "eventeditdialog.h"
#include "eventreminders.h"
#include "eventrights.h"
#include "eventtiming.h"
#include "firstdayofweek.h"
#include "icstransfer.h"
#include "invitations.h"
#include "meetinglinks.h"
#include "monthdelegate.h"
#include "monthmodel.h"
#include "recurrenceedit.h"
#include "repeatrule.h"
#include "subscribedialog.h"
#include "widgets/columnnavigator.h"
#include "widgets/featureaccordion.h"
#include "widgets/folderaccordion.h"
#include "widgets/pinnedviews.h"
#include "yearview.h"

#include <Akonadi/AgentManager>
#include <Akonadi/CalendarUtils>
#include <Akonadi/ETMCalendar>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/History>
#include <Akonadi/IncidenceChanger>
#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>

#include <KCalendarCore/Event>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KSharedConfig>
#include <KStandardGuiItem>

#include <QAction>
#include <QClipboard>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QTableView>
#include <QTextBrowser>
#include <QTextDocumentFragment>
#include <QTimeZone>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>

#include <functional>
#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto configGroupName = "CalendarWorkspace"_L1;
constexpr auto viewKey = "View";
/** The pinned views above the calendars (#566). */
constexpr int calendarPinnedToday = 0;
constexpr int calendarPinnedUpcoming = 1;
constexpr int calendarPinnedInvitations = 2;
// 0 follows the locale; 1 to 7 are Monday to Sunday.
constexpr auto firstDayKey = "FirstDayOfWeek";
constexpr auto customLengthKey = "CustomLength";
constexpr auto customUnitKey = "CustomUnit";

enum DayListRole {
    IncidenceRole = Qt::UserRole + 1,
    StartRole,
    EndRole,
    AllDayRole,
};

QString dateTimeText(const QDateTime &time, bool allDay)
{
    return allDay ? QLocale().toString(time.date(), QLocale::LongFormat)
                  : QLocale().toString(time.toTimeZone(QTimeZone::systemTimeZone()), QLocale::LongFormat);
}
}

CalendarWorkspace::CalendarWorkspace(QWidget *parent)
    : QWidget(parent)
    , mCalendar(new Akonadi::ETMCalendar(QStringList{KCalendarCore::Event::eventMimeType()}))
    , mCalendarView(new QTreeView(this))
    , mAgendaView(new QTreeView(this))
    , mAgendaStack(new QStackedWidget(this))
    , mEmptyLabel(new QLabel(this))
    , mViewStack(new QStackedWidget(this))
    , mMonthPage(new QWidget(this))
    , mMonthView(new QTableView(mMonthPage))
    , mMonthLabel(new QLabel(mMonthPage))
    , mAgendaButton(new QToolButton(this))
    , mMonthButton(new QToolButton(this))
    , mDayLabel(new QLabel(this))
    , mDayList(new QListWidget(this))
    , mDetails(new QTextBrowser(this))
    , mChanger(new Akonadi::IncidenceChanger(this))
    , mNewButton(new QPushButton(QIcon::fromTheme(u"appointment-new-symbolic"_s), i18nc("@action:button", "New Event…"), this))
    , mEditButton(new QPushButton(QIcon::fromTheme(u"document-edit-symbolic"_s), i18nc("@action:button", "Edit…"), this))
    , mDeleteButton(new QPushButton(QIcon::fromTheme(u"edit-delete-symbolic"_s), i18nc("@action:button", "Delete…"), this))
    , mMessage(new KMessageWidget(this))
{
    setObjectName(u"calendarWorkspace"_s);
    mSources = new CalendarSources(mCalendar, u"Calendars"_s, KCalendarCore::Event::eventMimeType(), this);
    mCalendarView->setObjectName(u"calendarList"_s);
    mCalendarView->setAccessibleName(i18nc("@info:whatsthis", "Calendars"));
    mCalendarView->setModel(mSources->model());
    mCalendarView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mCalendarView, &QWidget::customContextMenuRequested, this, &CalendarWorkspace::showCalendarMenu);
    mCalendarView->header()->setVisible(false);
    // One account at a time under its header, as in Mail (#556).
    mCalendarColumn = FeatureAccordion::column(mCalendarView, this);
    mAccordion = FeatureAccordion::install(mCalendarView, FeatureAccordion::Kind::Calendars, u"CalendarAccordion"_s);
    mAccordionAction = FeatureAccordion::toggleAction(mAccordion, FeatureAccordion::Kind::Calendars, this);
    connect(mCalendarView->model(), &QAbstractItemModel::rowsInserted, mCalendarView, [this]() {
        mCalendarView->expandAll();
    });

    mAgenda = new AgendaModel(mCalendar, this);
    mAgendaView->setObjectName(u"agendaView"_s);
    mAgendaView->setAccessibleName(i18nc("@info:whatsthis", "Agenda"));
    mAgendaView->setModel(mAgenda);
    mAgendaView->setUniformRowHeights(true);
    mAgendaView->setAllColumnsShowFocus(true);
    mAgendaView->header()->setSectionResizeMode(AgendaModel::WhenColumn, QHeaderView::ResizeToContents);
    mAgendaView->header()->setStretchLastSection(true);
    connect(mAgenda, &QAbstractItemModel::modelReset, this, &CalendarWorkspace::updateEmptyState);

    // Pinned views above the calendars (#566): today hour by hour, and the agenda from today on.
    mPinned = new PinnedViews(mCalendarColumn);
    mPinned->setObjectName(u"calendarPinnedViews"_s);
    mPinned->setAccessibleName(i18nc("@info:whatsthis", "Calendar views"));
    mPinned->addView(calendarPinnedToday,
                     QIcon::fromTheme(u"go-jump-today-symbolic"_s),
                     i18nc("@item pinned calendar view", "Today"),
                     i18nc("@info:tooltip", "Today hour by hour, with the number of today's events"));
    mPinned->addView(calendarPinnedUpcoming,
                     QIcon::fromTheme(u"view-calendar-upcoming-events-symbolic"_s),
                     i18nc("@item pinned calendar view", "Upcoming"),
                     i18nc("@info:tooltip", "The events from today on, in the agenda"));
    mPinned->addView(calendarPinnedInvitations,
                     QIcon::fromTheme(u"meeting-attending-symbolic"_s),
                     i18nc("@item pinned calendar view", "Invitations"),
                     i18nc("@info:tooltip", "Events you are invited to that wait for your answer"));
    static_cast<QBoxLayout *>(mCalendarColumn->layout())->insertWidget(0, mPinned);
    mPinned->continueInto(mAccordion, mCalendarView);
    // Choosing only changes the view, so Up and Down can go on through the column.
    connect(mPinned, &PinnedViews::chosen, this, [this](int id) {
        if (id == calendarPinnedToday) {
            showToday();
        } else if (id == calendarPinnedUpcoming || id == calendarPinnedInvitations) {
            showAgenda(id == calendarPinnedInvitations);
        }
    });
    connect(mAgenda, &AgendaModel::rebuilt, this, &CalendarWorkspace::updatePinnedCounts);
    updatePinnedCounts();
    connect(mAgenda, &QAbstractItemModel::rowsInserted, this, &CalendarWorkspace::updateEmptyState);
    connect(mAgenda, &QAbstractItemModel::rowsRemoved, this, &CalendarWorkspace::updateEmptyState);
    connect(mAgendaView->selectionModel(), &QItemSelectionModel::currentChanged, this, [this](const QModelIndex &index) {
        if (mView == View::Agenda) {
            showOccurrence(index);
        }
    });

    mMonth = new MonthModel(mCalendar, this);
    mMonthView->setObjectName(u"monthView"_s);
    mMonthView->setAccessibleName(i18nc("@info:whatsthis", "Month"));
    mMonthView->setModel(mMonth);
    mMonthView->setItemDelegate(new MonthDelegate(mMonthView));
    mMonthView->setSelectionMode(QAbstractItemView::SingleSelection);
    mMonthView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mMonthView->setWordWrap(false);
    mMonthView->verticalHeader()->setVisible(false);
    mMonthView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    mMonthView->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    mMonthView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mMonthView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mMonthView->installEventFilter(this);
    connect(mMonthView->selectionModel(), &QItemSelectionModel::currentChanged, this, [this](const QModelIndex &index) {
        if (index.isValid()) {
            showDay(index.data(MonthModel::DateRole).toDate());
        }
    });
    // The grid is rebuilt when the calendar changes; the chosen day stays chosen.
    connect(mMonth, &QAbstractItemModel::modelReset, this, [this]() {
        mMonthView->setCurrentIndex(mMonth->indexOf(mChosenDay));
        showDay(mChosenDay);
    });
    connect(mMonthView, &QTableView::doubleClicked, this, [this](const QModelIndex &index) {
        if (index.isValid()) {
            newEventOn(index.data(MonthModel::DateRole).toDate());
        }
    });
    mMonthLabel->setObjectName(u"monthLabel"_s);
    QFont monthFont = mMonthLabel->font();
    monthFont.setBold(true);
    mMonthLabel->setFont(monthFont);
    mPreviousButton = new QToolButton(mMonthPage);
    mPreviousButton->setObjectName(u"monthPrevious"_s);
    mPreviousButton->setIcon(QIcon::fromTheme(u"go-previous-symbolic"_s));
    connect(mPreviousButton, &QToolButton::clicked, this, [this]() {
        stepPeriod(-1);
    });
    auto todayButton = new QPushButton(i18nc("@action:button go to the current day", "Today"), mMonthPage);
    todayButton->setObjectName(u"monthToday"_s);
    connect(todayButton, &QPushButton::clicked, this, [this]() {
        mMonth->setToday(QDate::currentDate());
        showMonth(QDate::currentDate());
    });
    mNextButton = new QToolButton(mMonthPage);
    mNextButton->setObjectName(u"monthNext"_s);
    mNextButton->setIcon(QIcon::fromTheme(u"go-next-symbolic"_s));
    connect(mNextButton, &QToolButton::clicked, this, [this]() {
        stepPeriod(1);
    });
    auto monthNavigation = new QHBoxLayout;
    monthNavigation->addWidget(mPreviousButton);
    monthNavigation->addWidget(todayButton);
    monthNavigation->addWidget(mNextButton);
    monthNavigation->addWidget(mMonthLabel, 1);
    auto monthLayout = new QVBoxLayout(mMonthPage);
    monthLayout->setContentsMargins({});
    monthLayout->addLayout(monthNavigation);
    monthLayout->addWidget(mMonthView, 1);

    mDayLabel->setObjectName(u"dayLabel"_s);
    mDayList->setObjectName(u"dayEvents"_s);
    mDayList->setAccessibleName(i18nc("@info:whatsthis", "Events of the chosen day"));
    mDayLabel->setBuddy(mDayList);
    connect(mDayList, &QListWidget::currentRowChanged, this, &CalendarWorkspace::showDayOccurrence);
    connect(mDayList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        if (item && item->data(IncidenceRole).value<KCalendarCore::Incidence::Ptr>()) {
            editEvent();
        }
    });

    mAgendaButton->setObjectName(u"viewAgenda"_s);
    mAgendaButton->setIcon(QIcon::fromTheme(u"view-calendar-agenda"_s));
    mAgendaButton->setText(i18nc("@action:button calendar view", "Agenda"));
    mMonthButton->setObjectName(u"viewMonth"_s);
    mMonthButton->setIcon(QIcon::fromTheme(u"view-calendar-month"_s));
    mMonthButton->setText(i18nc("@action:button calendar view", "Month"));
    mWeekButton = new QToolButton(this);
    mWeekButton->setObjectName(u"viewWeek"_s);
    mWeekButton->setIcon(QIcon::fromTheme(u"view-calendar-week"_s));
    mWeekButton->setText(i18nc("@action:button calendar view", "Week"));
    mWorkWeekButton = new QToolButton(this);
    mWorkWeekButton->setObjectName(u"viewWorkWeek"_s);
    mWorkWeekButton->setIcon(QIcon::fromTheme(u"view-calendar-workweek"_s));
    mWorkWeekButton->setText(i18nc("@action:button calendar view", "Work Week"));
    mWorkWeekButton->setToolTip(i18nc("@info:tooltip", "The working days of the week, from your region's settings"));
    mCustomButton = new QToolButton(this);
    mCustomButton->setObjectName(u"viewCustom"_s);
    mCustomButton->setIcon(QIcon::fromTheme(u"view-calendar-upcoming-days"_s));
    mDayButton = new QToolButton(this);
    mDayButton->setObjectName(u"viewDay"_s);
    mDayButton->setIcon(QIcon::fromTheme(u"view-calendar-day"_s));
    mDayButton->setText(i18nc("@action:button calendar view", "Day"));
    mDayButton->setToolTip(i18nc("@info:tooltip", "The chosen day hour by hour"));
    mYearButton = new QToolButton(this);
    mYearButton->setObjectName(u"viewYear"_s);
    mYearButton->setIcon(QIcon::fromTheme(u"view-calendar-year"_s));
    mYearButton->setText(i18nc("@action:button calendar view", "Year"));
    mYearButton->setToolTip(i18nc("@info:tooltip", "Twelve months, with the days that have events in bold"));
    for (QToolButton *button : {mAgendaButton, mDayButton, mMonthButton, mWeekButton, mWorkWeekButton, mCustomButton, mYearButton}) {
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    }
    connect(mAgendaButton, &QToolButton::clicked, this, [this]() {
        showAgenda(false);
    });
    connect(mMonthButton, &QToolButton::clicked, this, [this]() {
        setView(View::Month);
    });
    connect(mWeekButton, &QToolButton::clicked, this, [this]() {
        setView(View::Week);
    });
    connect(mWorkWeekButton, &QToolButton::clicked, this, [this]() {
        setView(View::WorkWeek);
    });
    connect(mCustomButton, &QToolButton::clicked, this, [this]() {
        setView(View::Custom);
    });
    connect(mYearButton, &QToolButton::clicked, this, [this]() {
        setView(View::Year);
    });

    // The year view: twelve months; choosing a day opens its week.
    mYearPage = new QWidget(this);
    mYearView = new YearView(mCalendar, mYearPage);
    mYearLabel = new QLabel(mYearPage);
    mYearLabel->setObjectName(u"yearLabel"_s);
    QFont yearFont = mYearLabel->font();
    yearFont.setBold(true);
    mYearLabel->setFont(yearFont);
    auto previousYear = new QToolButton(mYearPage);
    previousYear->setObjectName(u"yearPrevious"_s);
    previousYear->setIcon(QIcon::fromTheme(u"go-previous-symbolic"_s));
    previousYear->setText(i18nc("@action:button", "Previous Year"));
    previousYear->setToolTip(previousYear->text());
    connect(previousYear, &QToolButton::clicked, this, [this]() {
        showYear(mChosenDay.addYears(-1));
    });
    auto thisYear = new QPushButton(i18nc("@action:button go to the current year", "This Year"), mYearPage);
    connect(thisYear, &QPushButton::clicked, this, [this]() {
        mYearView->setToday(QDate::currentDate());
        showYear(QDate::currentDate());
    });
    auto nextYear = new QToolButton(mYearPage);
    nextYear->setObjectName(u"yearNext"_s);
    nextYear->setIcon(QIcon::fromTheme(u"go-next-symbolic"_s));
    nextYear->setText(i18nc("@action:button", "Next Year"));
    nextYear->setToolTip(nextYear->text());
    connect(nextYear, &QToolButton::clicked, this, [this]() {
        showYear(mChosenDay.addYears(1));
    });
    auto yearNavigation = new QHBoxLayout;
    yearNavigation->addWidget(previousYear);
    yearNavigation->addWidget(thisYear);
    yearNavigation->addWidget(nextYear);
    yearNavigation->addWidget(mYearLabel, 1);
    auto yearLayout = new QVBoxLayout(mYearPage);
    yearLayout->setContentsMargins({});
    yearLayout->addLayout(yearNavigation);
    yearLayout->addWidget(mYearView, 1);
    connect(mYearView, &YearView::dateChosen, this, [this](QDate date) {
        mChosenDay = date;
        setView(View::Day);
    });
    connect(mDayButton, &QToolButton::clicked, this, [this]() {
        setView(View::Day);
    });

    // The day view: the chosen day hour by hour, sharing the day's list and details on the right.
    mDayPage = new QWidget(this);
    mDayView = new DayView(mDayPage);
    mDayView->installEventFilter(this);
    mDayPageLabel = new QLabel(mDayPage);
    mDayPageLabel->setObjectName(u"dayPageLabel"_s);
    QFont dayFont = mDayPageLabel->font();
    dayFont.setBold(true);
    mDayPageLabel->setFont(dayFont);
    auto previousDay = new QToolButton(mDayPage);
    mDayPrevious = previousDay;
    previousDay->setObjectName(u"dayPrevious"_s);
    previousDay->setIcon(QIcon::fromTheme(u"go-previous-symbolic"_s));
    previousDay->setText(i18nc("@action:button", "Previous Day"));
    previousDay->setToolTip(previousDay->text());
    connect(previousDay, &QToolButton::clicked, this, [this]() {
        stepPeriod(-1);
    });
    auto today = new QPushButton(i18nc("@action:button go to the current day", "Today"), mDayPage);
    connect(today, &QPushButton::clicked, this, [this]() {
        mMonth->setToday(QDate::currentDate());
        showMonth(QDate::currentDate());
    });
    auto nextDay = new QToolButton(mDayPage);
    mDayNext = nextDay;
    nextDay->setObjectName(u"dayNext"_s);
    nextDay->setIcon(QIcon::fromTheme(u"go-next-symbolic"_s));
    nextDay->setText(i18nc("@action:button", "Next Day"));
    nextDay->setToolTip(nextDay->text());
    connect(nextDay, &QToolButton::clicked, this, [this]() {
        stepPeriod(1);
    });
    auto dayNavigation = new QHBoxLayout;
    dayNavigation->addWidget(previousDay);
    dayNavigation->addWidget(today);
    dayNavigation->addWidget(nextDay);
    dayNavigation->addWidget(mDayPageLabel, 1);
    auto dayLayout = new QVBoxLayout(mDayPage);
    dayLayout->setContentsMargins({});
    dayLayout->addLayout(dayNavigation);
    dayLayout->addWidget(mDayView, 1);
    // An event chosen here is a row of its day's list, so the details, Edit, and Delete follow it.
    const auto chooseInDayList = [this](QDate day, int index) {
        if (day != mChosenDay) {
            // Another day of the week shown: its list comes first.
            mMonthView->setCurrentIndex(mMonth->indexOf(day));
        }
        mDayList->setCurrentRow(index);
    };
    connect(mDayView, &DayView::occurrenceChosen, this, chooseInDayList);
    connect(mDayView, &DayView::occurrenceActivated, this, [this, chooseInDayList](QDate day, int index) {
        chooseInDayList(day, index);
        editEvent();
    });
    connect(mDayView, &DayView::newEventRequested, this, &CalendarWorkspace::newEventAt);
    connect(mDayView, &DayView::occurrenceRetimed, this, &CalendarWorkspace::retimeOccurrence);
    connect(mDayView, &DayView::newEventTyped, this, &CalendarWorkspace::addTypedEvent);
    mUndoAction = new QAction(QIcon::fromTheme(u"edit-undo-symbolic"_s), i18nc("@action:button", "Undo"), this);
    connect(mUndoAction, &QAction::triggered, this, [this]() {
        mMessage->animatedHide();
        mChanger->history()->undo(this);
    });
    // After a save that failed, the dialog again with the values that were not saved (#602).
    mEditAgainAction = new QAction(QIcon::fromTheme(u"document-edit-symbolic"_s), i18nc("@action:button", "Edit Again"), this);
    mEditAgainAction->setObjectName(u"eventEditAgain"_s);
    connect(mEditAgainAction, &QAction::triggered, this, &CalendarWorkspace::editAgain);
    connect(mDayList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (mViewStack->currentWidget() == mDayPage) {
            mDayView->setCurrent(mChosenDay, row);
        }
    });

    mEmptyLabel->setObjectName(u"agendaEmpty"_s);
    mEmptyLabel->setWordWrap(true);
    mEmptyLabel->setAlignment(Qt::AlignCenter);
    mAgendaStack->addWidget(mAgendaView);
    mAgendaStack->addWidget(mEmptyLabel);

    mDetails->setObjectName(u"eventDetails"_s);
    mDetails->setOpenLinks(false);
    mDetails->setPlaceholderText(i18nc("@info:placeholder", "Choose an event to see its details."));

    // Changes are saved through Akonadi; errors show here rather than in dialogs of their own.
    mChanger->setShowDialogsOnError(false);
    mChanger->setDestinationPolicy(Akonadi::IncidenceChanger::DestinationPolicyNeverAsk);
    // No invitation email of its own: the event dialog asks first, and a CalDAV server sends them (#454).
    mChanger->setGroupwareCommunication(false);
    connect(mChanger,
            &Akonadi::IncidenceChanger::createFinished,
            this,
            [this](int changeId, const Akonadi::Item &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                const Unsaved unsaved = mSaving.take(changeId);
                if (mImport.pending.contains(changeId)) {
                    finishImportStep(changeId, result == Akonadi::IncidenceChanger::ResultCodeSuccess);
                } else if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    offerEditAgain(unsaved, i18nc("@info %1 is the error message", "The event could not be added: %1", error));
                }
            });
    connect(mChanger,
            &Akonadi::IncidenceChanger::modifyFinished,
            this,
            [this](int changeId, const Akonadi::Item &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                const Unsaved unsaved = mSaving.take(changeId);
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    offerEditAgain(unsaved, i18nc("@info %1 is the error message", "The event could not be changed: %1", error));
                }
            });
    connect(mChanger,
            &Akonadi::IncidenceChanger::deleteFinished,
            this,
            [this](int, const QList<Akonadi::Item::Id> &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    showError(i18nc("@info %1 is the error message", "The event could not be deleted: %1", error));
                }
            });
    mNewButton->setObjectName(u"eventNew"_s);
    mEditButton->setObjectName(u"eventEdit"_s);
    mDeleteButton->setObjectName(u"eventDelete"_s);
    connect(mNewButton, &QPushButton::clicked, this, &CalendarWorkspace::newEvent);
    connect(mEditButton, &QPushButton::clicked, this, &CalendarWorkspace::editEvent);
    connect(mDeleteButton, &QPushButton::clicked, this, &CalendarWorkspace::deleteEvent);
    connect(mAgendaView, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        if (index.data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>()) {
            editEvent();
        }
    });
    mEditButton->setEnabled(false);
    mDeleteButton->setEnabled(false);

    mViewStack->addWidget(mAgendaStack);
    mViewStack->addWidget(mMonthPage);
    mViewStack->addWidget(mYearPage);
    mViewStack->addWidget(mDayPage);
    auto viewRow = new QHBoxLayout;
    viewRow->addWidget(mAgendaButton);
    viewRow->addWidget(mDayButton);
    viewRow->addWidget(mMonthButton);
    viewRow->addWidget(mWeekButton);
    viewRow->addWidget(mWorkWeekButton);
    viewRow->addWidget(mCustomButton);
    viewRow->addWidget(mYearButton);
    viewRow->addStretch(1);
    auto optionsButton = new QToolButton(this);
    optionsButton->setObjectName(u"viewOptions"_s);
    optionsButton->setIcon(QIcon::fromTheme(u"configure-symbolic"_s));
    optionsButton->setToolTip(
        i18nc("@info:tooltip", "First day of the week, the custom view's length, the calendar list, hidden calendars, .ics files, and calendar subscriptions"));
    optionsButton->setAccessibleName(i18nc("@action:button", "View Options"));
    optionsButton->setPopupMode(QToolButton::InstantPopup);
    auto optionsMenu = new QMenu(optionsButton);
    connect(optionsMenu, &QMenu::aboutToShow, this, [this, optionsMenu]() {
        fillViewOptions(optionsMenu);
    });
    optionsButton->setMenu(optionsMenu);
    // Today in Day, from the views of several days; Agenda and Day show today already.
    mTodayButton = new QToolButton(this);
    mTodayButton->setObjectName(u"viewToday"_s);
    mTodayButton->setIcon(QIcon::fromTheme(u"go-jump-today-symbolic"_s));
    mTodayButton->setText(i18nc("@action:button open the current day", "Today"));
    mTodayButton->setToolTip(i18nc("@info:tooltip", "Open today in the Day view"));
    mTodayButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    connect(mTodayButton, &QToolButton::clicked, this, &CalendarWorkspace::goToToday);
    viewRow->addWidget(mTodayButton);
    viewRow->addWidget(optionsButton);
    auto agendaColumn = new QWidget(this);
    auto agendaLayout = new QVBoxLayout(agendaColumn);
    agendaLayout->setContentsMargins({});
    agendaLayout->addLayout(viewRow);
    agendaLayout->addWidget(mViewStack, 1);
    agendaLayout->addWidget(mNewButton);
    auto detailColumn = new QWidget(this);
    auto detailLayout = new QVBoxLayout(detailColumn);
    detailLayout->setContentsMargins({});
    detailLayout->addWidget(mDayLabel);
    detailLayout->addWidget(mDayList, 1);
    detailLayout->addWidget(mDetails, 2);
    auto buttonRow = new QHBoxLayout;
    mJoinButton = new QPushButton(QIcon::fromTheme(u"call-start-symbolic"_s), i18nc("@action:button join an online meeting", "Join"), this);
    mJoinButton->setObjectName(u"eventJoin"_s);
    mJoinButton->hide();
    connect(mJoinButton, &QPushButton::clicked, this, [this]() {
        if (mMeeting.isValid()) {
            QDesktopServices::openUrl(mMeeting);
        }
    });
    buttonRow->addWidget(mJoinButton);
    // Answers to an invitation, saved offline and passed on by the server when the account syncs (#578).
    mAcceptButton = new QPushButton(QIcon::fromTheme(u"dialog-ok-apply-symbolic"_s), i18nc("@action:button an invitation", "Accept"), this);
    mAcceptButton->setObjectName(u"eventAccept"_s);
    mMaybeButton = new QPushButton(QIcon::fromTheme(u"dialog-question-symbolic"_s), i18nc("@action:button an invitation", "Maybe"), this);
    mMaybeButton->setObjectName(u"eventMaybe"_s);
    mDeclineButton = new QPushButton(QIcon::fromTheme(u"dialog-cancel-symbolic"_s), i18nc("@action:button an invitation", "Decline"), this);
    mDeclineButton->setObjectName(u"eventDecline"_s);
    const std::pair<QPushButton *, KCalendarCore::Attendee::PartStat> answers[] = {
        {mAcceptButton, KCalendarCore::Attendee::Accepted},
        {mMaybeButton, KCalendarCore::Attendee::Tentative},
        {mDeclineButton, KCalendarCore::Attendee::Declined},
    };
    for (const auto &[button, answer] : answers) {
        button->setToolTip(i18nc("@info:tooltip", "Saves your answer; the calendar's server tells the organizer when the account syncs"));
        button->hide();
        connect(button, &QPushButton::clicked, this, [this, answer]() {
            answerInvitation(answer);
        });
        buttonRow->addWidget(button);
    }
    buttonRow->addWidget(mEditButton);
    buttonRow->addWidget(mDeleteButton);
    buttonRow->addStretch(1);
    detailLayout->addLayout(buttonRow);

    mMessage->setObjectName(u"calendarMessage"_s);
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setWordWrap(true);
    mMessage->hide();

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"calendarSplitter"_s);
    splitter->addWidget(mCalendarColumn);
    splitter->addWidget(agendaColumn);
    splitter->addWidget(detailColumn);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setStretchFactor(2, 2);
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(mMessage);
    layout->addWidget(splitter, 1);

    // Calendars > agenda or month > the day's events and details, for Left and Right (roadmap M00 item 7).
    auto navigator = new ColumnNavigator(this);
    navigator->setColumns({
        {mCalendarColumn,
         [this]() {
             mCalendarView->setFocus(Qt::OtherFocusReason);
         }},
        {agendaColumn,
         [this]() {
             if (mView == View::Day || mView == View::Week || mView == View::WorkWeek) {
                 mDayView->setFocus(Qt::OtherFocusReason);
             } else if (mView == View::Year) {
                 mYearView->setFocus(Qt::OtherFocusReason);
             } else if (mView != View::Agenda) {
                 mMonthView->setFocus(Qt::OtherFocusReason);
             } else {
                 mAgendaStack->currentWidget()->setFocus(Qt::OtherFocusReason);
             }
         }},
        {detailColumn,
         [this]() {
             if (mView != View::Agenda) {
                 mDayList->setFocus(Qt::OtherFocusReason);
             } else {
                 mDetails->setFocus(Qt::OtherFocusReason);
             }
         }},
    });
    // Names for one column at a time, above the columns (#562).
    navigator->setTitles({i18nc("@title:column", "Calendars"), i18nc("@title:column", "Events"), i18nc("@title:column", "Details")});
    layout->insertWidget(layout->indexOf(splitter), navigator->pathBar(this));

    // Calendars arrive as the local copy loads; until then the agenda may be empty.
    connect(mCalendar.data(), &Akonadi::ETMCalendar::collectionsAdded, this, &CalendarWorkspace::updateEmptyState);
    updateEmptyState();

    const KConfigGroup settings = KSharedConfig::openConfig()->group(configGroupName);
    const bool customWeeks = settings.readEntry(customUnitKey, QString()) == "weeks"_L1;
    setCustomLength(settings.readEntry(customLengthKey, customWeeks ? mMonth->customWeeks() : mMonth->customDays()), customWeeks);
    setFirstDayOfWeekSetting(settings.readEntry(firstDayKey, 0));
    showMonth(QDate::currentDate());
    const QString view = settings.readEntry(viewKey, u"agenda"_s);
    setView(view == "month"_L1          ? View::Month
                : view == "week"_L1     ? View::Week
                : view == "workweek"_L1 ? View::WorkWeek
                : view == "custom"_L1   ? View::Custom
                : view == "year"_L1     ? View::Year
                : view == "day"_L1      ? View::Day
                                        : View::Agenda);
    // Say what is missing when Local Calendar can't be made (#612).
    connect(LocalSources::self(), &LocalSources::failed, this, [this](LocalSources::Kind kind, const QString &message) {
        if (kind == LocalSources::Kind::Calendar) {
            showError(message);
        }
    });
    // Events go to Local Calendar when no other calendar is chosen (#373).
    LocalSources::self()->ensure(LocalSources::Kind::Calendar);
}

CalendarWorkspace::~CalendarWorkspace() = default;

bool CalendarWorkspace::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == mDayView && event->type() == QEvent::KeyPress) {
        switch (static_cast<QKeyEvent *>(event)->key()) {
        case Qt::Key_PageUp:
            stepPeriod(-1);
            return true;
        case Qt::Key_PageDown:
            stepPeriod(1);
            return true;
        default:
            break;
        }
    }
    if (watched == mMonthView && event->type() == QEvent::KeyPress) {
        switch (static_cast<QKeyEvent *>(event)->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            newEventOn(mChosenDay);
            return true;
        case Qt::Key_PageUp:
            stepPeriod(-1);
            return true;
        case Qt::Key_PageDown:
            stepPeriod(1);
            return true;
        default:
            break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void CalendarWorkspace::setView(View view)
{
    mView = view;
    // The month and week views share the grid and the day's list; the year has a page of its own.
    const bool grid = view != View::Agenda && view != View::Year;
    mAgendaButton->setChecked(view == View::Agenda);
    mMonthButton->setChecked(view == View::Month);
    mWeekButton->setChecked(view == View::Week);
    mWorkWeekButton->setChecked(view == View::WorkWeek);
    mCustomButton->setChecked(view == View::Custom);
    mYearButton->setChecked(view == View::Year);
    mDayButton->setChecked(view == View::Day);
    mTodayButton->setVisible(view != View::Agenda && view != View::Day);
    const bool week = view == View::Week || view == View::WorkWeek;
    // Day, Week, and Work Week are hour grids (#372, #453).
    const bool hours = view == View::Day || week;
    mViewStack->setCurrentWidget(view == View::Year ? mYearPage : hours ? mDayPage : grid ? mMonthPage : static_cast<QWidget *>(mAgendaStack));
    mDayLabel->setVisible(grid);
    mDayList->setVisible(grid);
    mDayPrevious->setText(week ? i18nc("@action:button", "Previous Week") : i18nc("@action:button", "Previous Day"));
    mDayNext->setText(week ? i18nc("@action:button", "Next Week") : i18nc("@action:button", "Next Day"));
    mDayPrevious->setToolTip(mDayPrevious->text());
    mDayNext->setToolTip(mDayNext->text());
    if (view == View::Month) {
        mPreviousButton->setText(i18nc("@action:button", "Previous Month"));
        mNextButton->setText(i18nc("@action:button", "Next Month"));
    } else if (week) {
        mPreviousButton->setText(i18nc("@action:button", "Previous Week"));
        mNextButton->setText(i18nc("@action:button", "Next Week"));
    } else {
        mPreviousButton->setText(i18nc("@action:button the custom calendar view's span", "Previous Period"));
        mNextButton->setText(i18nc("@action:button the custom calendar view's span", "Next Period"));
    }
    mPreviousButton->setToolTip(mPreviousButton->text());
    mNextButton->setToolTip(mNextButton->text());
    if (grid) {
        MonthModel::Span span = MonthModel::Span::Month;
        // The day view reads its day from the week around it.
        if (view == View::Week || view == View::Day) {
            span = MonthModel::Span::Week;
        } else if (view == View::WorkWeek) {
            span = MonthModel::Span::WorkWeek;
        } else if (view == View::Custom) {
            span = mCustomWeeks ? MonthModel::Span::Weeks : MonthModel::Span::Days;
        }
        mMonth->setSpan(span);
        showMonth(mChosenDay);
        showDayOccurrence(mDayList->currentRow());
    } else if (view == View::Year) {
        showYear(mChosenDay);
    } else {
        showOccurrence(mAgendaView->currentIndex());
    }
    KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
    const char *name = "agenda";
    switch (view) {
    case View::Agenda:
        break;
    case View::Month:
        name = "month";
        break;
    case View::Week:
        name = "week";
        break;
    case View::WorkWeek:
        name = "workweek";
        break;
    case View::Custom:
        name = "custom";
        break;
    case View::Year:
        name = "year";
        break;
    case View::Day:
        name = "day";
        break;
    }
    group.writeEntry(viewKey, QString::fromLatin1(name));
    updatePinned();
}

void CalendarWorkspace::updatePinnedCounts()
{
    // While the agenda lists only invitations, its counts are not every event's.
    if (!mAgenda->isFiltered()) {
        mPinned->setCount(calendarPinnedToday, mAgenda->occurrenceCount(AgendaModel::Today));
        mPinned->setCount(calendarPinnedUpcoming, mAgenda->occurrenceCount());
    }
    mPinned->setCount(calendarPinnedInvitations, Invitations::awaitingCount(mCalendar, yourEmails(), QDate::currentDate(), AgendaModel::defaultDays));
}

void CalendarWorkspace::showAgenda(bool invitationsOnly)
{
    if (invitationsOnly != mAgenda->isFiltered()) {
        if (invitationsOnly) {
            const QStringList emails = yourEmails();
            mAgenda->setFilter([emails](const KCalendarCore::Incidence::Ptr &incidence) {
                return Invitations::awaitsYourAnswer(incidence, emails);
            });
        } else {
            mAgenda->setFilter({});
        }
    }
    setView(View::Agenda);
}

QStringList CalendarWorkspace::yourEmails()
{
    return KIdentityManagementCore::IdentityManager::self()->allEmails();
}

KCalendarCore::Person::List CalendarWorkspace::yourIdentities()
{
    const KIdentityManagementCore::IdentityManager *manager = KIdentityManagementCore::IdentityManager::self();
    KCalendarCore::Person::List identities;
    const auto add = [&identities](const KIdentityManagementCore::Identity &identity) {
        if (!identity.isNull() && !identity.primaryEmailAddress().isEmpty()) {
            identities.append(KCalendarCore::Person(identity.fullName(), identity.primaryEmailAddress()));
        }
    };
    add(manager->defaultIdentity());
    for (auto it = manager->begin(); it != manager->end(); ++it) {
        if (it->uoid() != manager->defaultIdentity().uoid()) {
            add(*it);
        }
    }
    return identities;
}

void CalendarWorkspace::prepareEventDialog(EventEditDialog *dialog, const Akonadi::Collection &calendar) const
{
    dialog->setFirstDayOfWeek(firstDayOfWeek(mFirstDaySetting));
    dialog->setYou(yourIdentities(), yourEmails());
    dialog->setCalendar(calendar);
}

void CalendarWorkspace::answerInvitation(KCalendarCore::Attendee::PartStat answer)
{
    const KCalendarCore::Incidence::Ptr incidence = currentIncidence();
    if (!incidence) {
        return;
    }
    const Akonadi::Item item = mCalendar->item(incidence);
    if (!item.isValid()) {
        return;
    }
    // A repeating event is answered for the whole series.
    KCalendarCore::Incidence::Ptr answered(incidence->clone());
    if (Invitations::answer(answered, yourEmails(), answer)) {
        Akonadi::Item changed = item;
        changed.setPayload<KCalendarCore::Incidence::Ptr>(answered);
        mChanger->modifyIncidence(changed, incidence, this);
    }
}

void CalendarWorkspace::updatePinned()
{
    if (!mPinned) {
        return;
    }
    if (mView == View::Agenda) {
        mPinned->choose(mAgenda->isFiltered() ? calendarPinnedInvitations : calendarPinnedUpcoming);
    } else if (mView == View::Day && mChosenDay == QDate::currentDate()) {
        mPinned->choose(calendarPinnedToday);
    } else {
        mPinned->choose(-1);
    }
}

void CalendarWorkspace::showMonth(QDate day)
{
    mChosenDay = day;
    // Rebuilding the grid chooses mChosenDay again; see the modelReset connection.
    mMonth->setMonth(day);
    if (mMonth->span() != MonthModel::Span::Month) {
        mMonthLabel->setText(i18nc("@title the first and last day of a week",
                                   "%1 – %2",
                                   QLocale().toString(mMonth->firstDay(), QLocale::ShortFormat),
                                   QLocale().toString(mMonth->lastDay(), QLocale::ShortFormat)));
        return;
    }
    mMonthLabel->setText(i18nc("@title month and year", "%1 %2", QLocale().standaloneMonthName(day.month()), QString::number(day.year())));
}

void CalendarWorkspace::showYear(QDate day)
{
    if (!day.isValid()) {
        day = QDate::currentDate();
    }
    mChosenDay = day;
    mYearView->selectDate(day);
    mYearLabel->setText(QString::number(day.year()));
}

void CalendarWorkspace::stepPeriod(int direction)
{
    if (mView == View::Day) {
        showMonth(mChosenDay.addDays(direction));
        return;
    }
    switch (mMonth->span()) {
    case MonthModel::Span::Month:
        showMonth(mChosenDay.addMonths(direction));
        return;
    case MonthModel::Span::Week:
    case MonthModel::Span::WorkWeek:
        showMonth(mChosenDay.addDays(7 * direction));
        return;
    case MonthModel::Span::Days:
        showMonth(mChosenDay.addDays(mMonth->customDays() * direction));
        return;
    case MonthModel::Span::Weeks:
        showMonth(mChosenDay.addDays(7 * mMonth->customWeeks() * direction));
        return;
    }
}

Qt::DayOfWeek CalendarWorkspace::firstDayOfWeek(int setting)
{
    return FirstDayOfWeek::fromSetting(setting);
}

void CalendarWorkspace::setFirstDayOfWeekSetting(int setting)
{
    mFirstDaySetting = setting >= Qt::Monday && setting <= Qt::Sunday ? setting : 0;
    const Qt::DayOfWeek day = firstDayOfWeek(mFirstDaySetting);
    mMonth->setFirstDayOfWeek(day);
    if (mYearView) {
        mYearView->setFirstDayOfWeek(day);
    }
    mAgenda->setFirstDayOfWeek(day);
    KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
    group.writeEntry(firstDayKey, mFirstDaySetting);
    if (mMonth->span() != MonthModel::Span::Month) {
        showMonth(mChosenDay);
    }
}

void CalendarWorkspace::setCustomLength(int count, bool weeks)
{
    mCustomWeeks = weeks;
    if (weeks) {
        mMonth->setCustomWeeks(count);
    } else {
        mMonth->setCustomDays(count);
    }
    const int length = weeks ? mMonth->customWeeks() : mMonth->customDays();
    mCustomButton->setText(weeks ? i18ncp("@action:button calendar view", "%1 Week", "%1 Weeks", length)
                                 : i18ncp("@action:button calendar view", "%1 Day", "%1 Days", length));
    KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
    group.writeEntry(customLengthKey, length);
    group.writeEntry(customUnitKey, weeks ? u"weeks"_s : u"days"_s);
    if (mView == View::Custom) {
        setView(View::Custom);
    }
}

void CalendarWorkspace::fillViewOptions(QMenu *menu)
{
    menu->clear();
    menu->addAction(mAccordionAction);
    menu->addSeparator();
    QMenu *firstDay = menu->addMenu(i18nc("@title:menu", "First Day of the Week"));
    auto addFirstDay = [this, firstDay](const QString &text, int setting) {
        QAction *action = firstDay->addAction(text, this, [this, setting]() {
            setFirstDayOfWeekSetting(setting);
        });
        action->setCheckable(true);
        action->setChecked(mFirstDaySetting == setting);
    };
    addFirstDay(i18nc("@action:inmenu first day of the week, %1 is a weekday", "System Default (%1)", QLocale().dayName(QLocale().firstDayOfWeek())), 0);
    firstDay->addSeparator();
    for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
        addFirstDay(QLocale().dayName(day), day);
    }
    QMenu *custom = menu->addMenu(i18nc("@title:menu", "Custom View"));
    for (int days = MonthModel::minimumDays; days <= MonthModel::maximumDays; ++days) {
        QAction *action = custom->addAction(i18ncp("@action:inmenu custom calendar view", "%1 Day", "%1 Days", days), this, [this, days]() {
            setCustomLength(days, false);
            setView(View::Custom);
        });
        action->setCheckable(true);
        action->setChecked(!mCustomWeeks && mMonth->customDays() == days);
    }
    custom->addSeparator();
    for (int weeks = MonthModel::minimumWeeks; weeks <= MonthModel::maximumWeeks; ++weeks) {
        QAction *action = custom->addAction(i18ncp("@action:inmenu custom calendar view", "%1 Week", "%1 Weeks", weeks), this, [this, weeks]() {
            setCustomLength(weeks, true);
            setView(View::Custom);
        });
        action->setCheckable(true);
        action->setChecked(mCustomWeeks && mMonth->customWeeks() == weeks);
    }
    menu->addSeparator();
    fillHiddenMenu(menu->addMenu(QIcon::fromTheme(u"view-visible-symbolic"_s), i18nc("@title:menu", "Hidden Calendars")));
    menu->addSeparator();
    menu->addAction(QIcon::fromTheme(u"document-import-symbolic"_s), i18nc("@action:inmenu", "Import .ics File…"), this, &CalendarWorkspace::importIcs);
    menu->addAction(QIcon::fromTheme(u"document-export-symbolic"_s), i18nc("@action:inmenu", "Export .ics File…"), this, &CalendarWorkspace::exportIcs);
    menu->addAction(QIcon::fromTheme(u"internet-services-symbolic"_s),
                    i18nc("@action:inmenu", "Subscribe to Calendar…"),
                    this,
                    &CalendarWorkspace::subscribeToCalendar);
}

void CalendarWorkspace::showDay(QDate day)
{
    mChosenDay = day;
    mDayLabel->setText(QLocale().toString(day, QLocale::LongFormat));
    // Keeps the chosen event chosen when the list is filled again.
    QString keptUid;
    QDateTime keptStart;
    if (const QListWidgetItem *current = mDayList->currentItem()) {
        if (const auto incidence = current->data(IncidenceRole).value<KCalendarCore::Incidence::Ptr>()) {
            keptUid = incidence->uid();
            keptStart = current->data(StartRole).toDateTime();
        }
    }
    int kept = -1;
    {
        const QSignalBlocker blocker(mDayList);
        mDayList->clear();
        const QList<MonthModel::Occurrence> occurrences = mMonth->occurrencesOn(day);
        const QStringList lines = mMonth->indexOf(day).data(MonthModel::EventLinesRole).toStringList();
        for (int row = 0; row < occurrences.size(); ++row) {
            const MonthModel::Occurrence &occurrence = occurrences.at(row);
            auto item = new QListWidgetItem(row < lines.size() ? lines.at(row) : occurrence.incidence->summary(), mDayList);
            item->setData(IncidenceRole, QVariant::fromValue(occurrence.incidence));
            item->setData(StartRole, occurrence.start);
            item->setData(EndRole, occurrence.end);
            item->setData(AllDayRole, occurrence.allDay);
            if (occurrence.incidence->uid() == keptUid && occurrence.start == keptStart) {
                kept = row;
            }
        }
        if (occurrences.isEmpty()) {
            auto item = new QListWidgetItem(i18nc("@info", "Nothing on this day. Press Enter or double-click the day to add an event."), mDayList);
            item->setFlags(Qt::NoItemFlags);
        }
        mDayList->setCurrentRow(kept);
    }
    if (mView == View::Day) {
        mDayPageLabel->setText(QLocale().toString(day, QLocale::LongFormat));
        mDayView->setOccurrences(day, mMonth->occurrencesOn(day));
        mDayView->setCurrent(kept);
    } else if (mView == View::Week || mView == View::WorkWeek) {
        // The week's days, as the grid lists them; a work week may skip days.
        QList<QDate> days;
        QList<QList<MonthModel::Occurrence>> occurrences;
        for (int column = 0; column < mMonth->columnCount(); ++column) {
            const QDate date = mMonth->index(0, column).data(MonthModel::DateRole).toDate();
            days.append(date);
            occurrences.append(mMonth->occurrencesOn(date));
        }
        if (!days.isEmpty()) {
            mDayPageLabel->setText(i18nc("@title the first and last day of a week",
                                         "%1 – %2",
                                         QLocale().toString(days.constFirst(), QLocale::ShortFormat),
                                         QLocale().toString(days.constLast(), QLocale::ShortFormat)));
        }
        mDayView->setDays(days, occurrences);
        mDayView->setCurrent(day, kept);
    }
    if (mView != View::Agenda) {
        showDayOccurrence(kept);
    }
    updatePinned();
}

void CalendarWorkspace::showDayOccurrence(int row)
{
    const QListWidgetItem *item = row >= 0 ? mDayList->item(row) : nullptr;
    if (!item) {
        showDetails({}, {}, {}, false);
        return;
    }
    showDetails(item->data(IncidenceRole).value<KCalendarCore::Incidence::Ptr>(),
                item->data(StartRole).toDateTime(),
                item->data(EndRole).toDateTime(),
                item->data(AllDayRole).toBool());
}

void CalendarWorkspace::focusPrimaryColumn()
{
    mCalendarView->setFocus(Qt::ShortcutFocusReason);
}

QString CalendarWorkspace::detailsHtml(const KCalendarCore::Incidence::Ptr &incidence,
                                       const QDateTime &start,
                                       const QDateTime &end,
                                       bool allDay,
                                       const QString &calendarName)
{
    if (!incidence) {
        return {};
    }
    QString html = u"<h3>"_s + (incidence->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)") : incidence->summary()).toHtmlEscaped()
        + u"</h3>"_s;
    QString when = dateTimeText(start, allDay);
    if (end.isValid() && end > start && (!allDay || end.date() != start.date())) {
        when = i18nc("@item event start and end", "%1 – %2", when, dateTimeText(end, allDay));
    }
    const auto row = [](const QString &label, const QString &value) {
        return u"<p><b>"_s + label.toHtmlEscaped() + u"</b> "_s + value.toHtmlEscaped() + u"</p>"_s;
    };
    html += row(i18nc("@label event time", "When:"), when);
    if (incidence->recurs()) {
        const std::optional<RepeatRule::Rule> rule = RepeatRule::read(incidence);
        html += row(i18nc("@label", "Repeats:"),
                    rule ? RepeatRule::describe(*rule, incidence->dtStart().toTimeZone(QTimeZone::systemTimeZone()).date())
                         : i18nc("@info a repeat rule the app cannot describe", "Yes, by a rule set in another app"));
    }
    if (!incidence->location().isEmpty()) {
        const QString location = incidence->locationIsRich() ? QTextDocumentFragment::fromHtml(incidence->location()).toPlainText() : incidence->location();
        html += row(i18nc("@label", "Where:"), location);
    }
    if (!calendarName.isEmpty()) {
        html += row(i18nc("@label", "Calendar:"), calendarName);
    }
    // Who is invited, each with their answer (#578).
    if (const QStringList attendees = Invitations::attendeeLines(incidence); !attendees.isEmpty()) {
        const KCalendarCore::Person organizer = incidence->organizer();
        if (!organizer.isEmpty()) {
            html += row(i18nc("@label", "Organizer:"), organizer.name().isEmpty() ? organizer.email() : organizer.name());
        }
        html += row(i18nc("@label people invited to an event", "Invited:"), QLocale().createSeparatedList(attendees));
    }
    if (const std::optional<QList<int>> reminders = EventReminders::offsetsOf(incidence); !reminders) {
        html += row(i18nc("@label", "Reminders:"), i18nc("@info reminders at a fixed time or repeating", "Set"));
    } else if (!reminders->isEmpty()) {
        QStringList described;
        for (const int offset : *reminders) {
            described.append(EventReminders::describe(offset, incidence->allDay()));
        }
        html += row(i18ncp("@label", "Reminder:", "Reminders:", reminders->size()), QLocale().createSeparatedList(described));
    }
    if (!incidence->description().isEmpty()) {
        // Shown as plain text: nothing in an event loads or runs.
        const QString description =
            incidence->descriptionIsRich() ? QTextDocumentFragment::fromHtml(incidence->description()).toPlainText() : incidence->description();
        html += u"<p style=\"white-space: pre-wrap\">"_s + description.toHtmlEscaped() + u"</p>"_s;
    }
    return html;
}

void CalendarWorkspace::showOccurrence(const QModelIndex &index)
{
    showDetails(index.data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>(),
                index.data(AgendaModel::StartRole).toDateTime(),
                index.data(AgendaModel::EndRole).toDateTime(),
                index.data(AgendaModel::AllDayRole).toBool());
}

void CalendarWorkspace::showDetails(const KCalendarCore::Incidence::Ptr &incidence, const QDateTime &start, const QDateTime &end, bool allDay)
{
    // Only where the calendar takes the change, saying why not otherwise (#602).
    const auto offer = [this, &incidence](QPushButton *button, EventRights::Action action) {
        const QString refusal = incidence ? refusalFor(incidence, action) : QString();
        button->setEnabled(incidence && refusal.isEmpty());
        button->setToolTip(refusal);
    };
    offer(mEditButton, EventRights::Action::Change);
    offer(mDeleteButton, EventRights::Action::Delete);
    // The place first, then the event's own link, then its description.
    mMeeting = incidence ? MeetingLinks::find({incidence->location(), incidence->url().toString(), incidence->description()}) : QUrl();
    mJoinButton->setVisible(mMeeting.isValid());
    mJoinButton->setToolTip(mMeeting.toDisplayString());
    if (!incidence) {
        mDetails->clear();
        for (QPushButton *button : {mAcceptButton, mMaybeButton, mDeclineButton}) {
            button->hide();
        }
        return;
    }
    const Akonadi::Item item = mCalendar->item(incidence);
    const Akonadi::Collection collection = mCalendar->collection(item.parentCollection().id());
    QString html = detailsHtml(incidence, start, end, allDay, collection.isValid() ? collection.displayName() : QString());
    // Your own answer, and the buttons to give it in a calendar you can change (#578).
    const KCalendarCore::Attendee yours = Invitations::yourAttendance(incidence, yourEmails());
    const bool invited = !yours.isNull();
    if (invited) {
        html +=
            u"<p><b>"_s + i18nc("@label", "Your answer:").toHtmlEscaped() + u"</b> "_s + Invitations::answerName(yours.status()).toHtmlEscaped() + u"</p>"_s;
    }
    mDetails->setHtml(html);
    const bool answerable = invited && collection.isValid() && (collection.rights() & Akonadi::Collection::CanChangeItem);
    for (QPushButton *button : {mAcceptButton, mMaybeButton, mDeclineButton}) {
        button->setVisible(answerable);
    }
    mAcceptButton->setEnabled(yours.status() != KCalendarCore::Attendee::Accepted);
    mMaybeButton->setEnabled(yours.status() != KCalendarCore::Attendee::Tentative);
    mDeclineButton->setEnabled(yours.status() != KCalendarCore::Attendee::Declined);
}

void CalendarWorkspace::updateEmptyState()
{
    if (mAgenda->rowCount() > 0) {
        mAgendaStack->setCurrentWidget(mAgendaView);
        mAgendaView->expandAll();
        return;
    }
    const bool anyCalendar = mCalendarView->model()->rowCount() > 0;
    mEmptyLabel->setText(anyCalendar ? i18nc("@info", "Nothing comes up in the next %1 days in the calendars shown.", AgendaModel::defaultDays)
                                     : i18nc("@info",
                                             "No calendars are available yet. Add a calendar account in Application > Accounts…, or wait for "
                                             "the local copy to load."));
    mAgendaStack->setCurrentWidget(mEmptyLabel);
}
Akonadi::Collection::List CalendarWorkspace::writableCalendars() const
{
    Akonadi::Collection::List calendars;
    const QAbstractItemModel *model = mCalendarView->model();
    const std::function<void(const QModelIndex &)> visit = [&](const QModelIndex &parent) {
        for (int row = 0; row < model->rowCount(parent); ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (collection.isValid() && collection.contentMimeTypes().contains(KCalendarCore::Event::eventMimeType())
                && (collection.rights() & Akonadi::Collection::CanCreateItem)) {
                calendars.append(collection);
            }
            visit(index);
        }
    };
    visit({});
    // Local Calendar first (#373), so new events go there when no other calendar is chosen.
    const QString local = LocalSources::identifier(LocalSources::Kind::Calendar);
    std::stable_partition(calendars.begin(), calendars.end(), [&local](const Akonadi::Collection &collection) {
        return !local.isEmpty() && collection.resource() == local;
    });
    return calendars;
}

QDateTime CalendarWorkspace::currentOccurrenceStart() const
{
    if (mView != View::Agenda) {
        const QListWidgetItem *item = mDayList->currentItem();
        return item ? item->data(StartRole).toDateTime() : QDateTime();
    }
    return mAgendaView->currentIndex().data(AgendaModel::StartRole).toDateTime();
}

CalendarWorkspace::Scope CalendarWorkspace::askScope(const QString &question, const QString &title)
{
    switch (KMessageBox::questionTwoActionsCancel(this,
                                                  question,
                                                  title,
                                                  KGuiItem(i18nc("@action:button", "This Occurrence"), u"view-calendar-day-symbolic"_s),
                                                  KGuiItem(i18nc("@action:button", "All Occurrences"), u"view-calendar-symbolic"_s))) {
    case KMessageBox::PrimaryAction:
        return Scope::ThisOccurrence;
    case KMessageBox::SecondaryAction:
        return Scope::AllOccurrences;
    default:
        return Scope::Cancel;
    }
}

KCalendarCore::Incidence::Ptr CalendarWorkspace::currentIncidence() const
{
    if (mView != View::Agenda) {
        const QListWidgetItem *item = mDayList->currentItem();
        return item ? item->data(IncidenceRole).value<KCalendarCore::Incidence::Ptr>() : KCalendarCore::Incidence::Ptr();
    }
    return mAgendaView->currentIndex().data(AgendaModel::IncidenceRole).value<KCalendarCore::Incidence::Ptr>();
}

void CalendarWorkspace::newEvent()
{
    // On the chosen day in the month view; in the agenda on the chosen occurrence's day, else today.
    if (mView != View::Agenda && mChosenDay.isValid()) {
        newEventOn(mChosenDay);
        return;
    }
    QDate day = QDate::currentDate();
    const QDateTime chosen = mAgendaView->currentIndex().data(AgendaModel::StartRole).toDateTime();
    if (chosen.isValid() && chosen.toTimeZone(QTimeZone::systemTimeZone()).date() > day) {
        day = chosen.toTimeZone(QTimeZone::systemTimeZone()).date();
    }
    newEventOn(day);
}

void CalendarWorkspace::newEventOn(QDate day)
{
    newEventAt(EventEditDialog::newEvent(day, QDateTime::currentDateTime())->dtStart());
}

void CalendarWorkspace::newEventAt(const QDateTime &start)
{
    // The usual length for a new event, starting at the hour asked for.
    const KCalendarCore::Event::Ptr event = EventEditDialog::newEvent(start.date(), QDateTime::currentDateTime());
    const qint64 length = event->dtStart().secsTo(event->dtEnd());
    event->setDtStart(start);
    event->setDtEnd(start.addSecs(length > 0 ? length : 3600));
    // In the chosen calendar when it takes events.
    const auto preferred = mCalendarView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    QPointer<EventEditDialog> dialog = new EventEditDialog(event, true, writableCalendars(), preferred.id(), this);
    prepareEventDialog(dialog);
    if (dialog->exec() == QDialog::Accepted && dialog) {
        const Akonadi::Collection calendar = dialog->chosenCalendar();
        if (calendar.isValid()) {
            saveEdited(dialog->editedEvent(), Akonadi::Item(), calendar);
        }
    }
    delete dialog;
}

void CalendarWorkspace::editEvent()
{
    const auto event = currentIncidence().dynamicCast<KCalendarCore::Event>();
    if (!event) {
        return;
    }
    Akonadi::Item item = mCalendar->item(event);
    if (!item.isValid()) {
        return;
    }
    // Enter and double-click say why, as the disabled Edit… button does (#602).
    if (const QString refusal = refusalFor(event, EventRights::Action::Change); !refusal.isEmpty()) {
        showError(refusal);
        return;
    }
    const QDateTime occurrence = currentOccurrenceStart();
    const Akonadi::Collection calendar = mCalendar->collection(item.parentCollection().id());
    if (event->recurs() && occurrence.isValid()) {
        const QString title = event->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)") : event->summary();
        const Scope scope = askScope(i18nc("@info %1 is an event title", "“%1” repeats. Change only this occurrence, or every time it happens?", title),
                                     i18nc("@title:window", "Edit Repeating Event"));
        if (scope == Scope::Cancel) {
            return;
        }
        if (scope == Scope::ThisOccurrence) {
            // Saved beside the series as an exception for that date.
            const KCalendarCore::Event::Ptr exception = RecurrenceEdit::occurrenceException(event, occurrence);
            QPointer<EventEditDialog> dialog = new EventEditDialog(exception, false, {}, -1, this);
            prepareEventDialog(dialog, calendar);
            if (dialog->exec() == QDialog::Accepted && dialog) {
                saveEdited(dialog->editedEvent(), Akonadi::Item(), calendar);
            }
            delete dialog;
            return;
        }
    }
    QPointer<EventEditDialog> dialog = new EventEditDialog(event, false, {}, -1, this);
    prepareEventDialog(dialog, calendar);
    if (dialog->exec() == QDialog::Accepted && dialog) {
        saveEdited(dialog->editedEvent(), item, calendar, event);
    }
    delete dialog;
}

void CalendarWorkspace::deleteEvent()
{
    const KCalendarCore::Incidence::Ptr incidence = currentIncidence();
    if (!incidence) {
        return;
    }
    const Akonadi::Item item = mCalendar->item(incidence);
    if (!item.isValid()) {
        return;
    }
    if (const QString refusal = refusalFor(incidence, EventRights::Action::Delete); !refusal.isEmpty()) {
        showError(refusal);
        return;
    }
    const QString title = incidence->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)") : incidence->summary();
    const QDateTime occurrence = currentOccurrenceStart();
    if (incidence->recurs() && occurrence.isValid()) {
        const Scope scope = askScope(i18nc("@info %1 is an event title", "“%1” repeats. Delete only this occurrence, or every time it happens?", title),
                                     i18nc("@title:window", "Delete Repeating Event"));
        if (scope == Scope::Cancel) {
            return;
        }
        if (scope == Scope::ThisOccurrence) {
            // The series stays, without that date.
            const auto event = incidence.dynamicCast<KCalendarCore::Event>();
            if (!event) {
                return;
            }
            Akonadi::Item changed = item;
            changed.setPayload<KCalendarCore::Incidence::Ptr>(RecurrenceEdit::withoutOccurrence(event, occurrence));
            mChanger->modifyIncidence(changed, incidence, this);
            return;
        }
        mChanger->deleteIncidence(item, this);
        return;
    }
    if (KMessageBox::warningContinueCancel(this,
                                           i18nc("@info %1 is an event title", "Delete “%1”?", title),
                                           i18nc("@title:window", "Delete Event"),
                                           KStandardGuiItem::del())
        != KMessageBox::Continue) {
        return;
    }
    if (incidence->hasRecurrenceId()) {
        deleteException(incidence, item);
        return;
    }
    mChanger->deleteIncidence(item, this);
}

void CalendarWorkspace::deleteException(const KCalendarCore::Incidence::Ptr &exception, const Akonadi::Item &item)
{
    // Deleting the changed occurrence alone would bring back the series' own one on that date.
    const auto series = mCalendar->event(exception->uid());
    const Akonadi::Item seriesItem = series ? mCalendar->item(series) : Akonadi::Item();
    mChanger->startAtomicOperation(i18nc("@info:status", "Deleting an occurrence"));
    mChanger->deleteIncidence(item, this);
    if (seriesItem.isValid() && series->recurs()) {
        Akonadi::Item changed = seriesItem;
        changed.setPayload<KCalendarCore::Incidence::Ptr>(RecurrenceEdit::withoutOccurrence(series, exception->recurrenceId()));
        mChanger->modifyIncidence(changed, series, this);
    }
    mChanger->endAtomicOperation();
}

void CalendarWorkspace::showError(const QString &message)
{
    mMessage->removeAction(mUndoAction);
    mMessage->removeAction(mEditAgainAction);
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setText(message);
    mMessage->animatedShow();
}

void CalendarWorkspace::showNotice(const QString &message)
{
    mMessage->removeAction(mUndoAction);
    mMessage->removeAction(mEditAgainAction);
    mMessage->setMessageType(KMessageWidget::Positive);
    mMessage->setText(message);
    mMessage->animatedShow();
}

void CalendarWorkspace::showUndo(const QString &message)
{
    mMessage->removeAction(mUndoAction);
    mMessage->removeAction(mEditAgainAction);
    mMessage->addAction(mUndoAction);
    mMessage->setMessageType(KMessageWidget::Information);
    mMessage->setText(message);
    mMessage->animatedShow();
}

QString CalendarWorkspace::refusalFor(const KCalendarCore::Incidence::Ptr &incidence, EventRights::Action action) const
{
    const Akonadi::Item item = mCalendar->item(incidence);
    const Akonadi::Collection calendar = item.isValid() ? mCalendar->collection(item.parentCollection().id()) : Akonadi::Collection();
    return EventRights::refusal(calendar, calendar.isValid() ? accountDisplayName(calendar.resource()) : QString(), action);
}

void CalendarWorkspace::saveEdited(const KCalendarCore::Event::Ptr &edited,
                                   Akonadi::Item item,
                                   const Akonadi::Collection &calendar,
                                   const KCalendarCore::Incidence::Ptr &original)
{
    // Saved on this computer at once, and sent to the account when it is online. The values
    // are kept until Akonadi has them, so a save that fails can be edited again (#602).
    Unsaved unsaved{KCalendarCore::Event::Ptr(edited->clone()), item.isValid() ? item.id() : Akonadi::Item::Id(-1), calendar};
    int changeId = -1;
    if (item.isValid()) {
        item.setPayload<KCalendarCore::Incidence::Ptr>(edited);
        changeId = mChanger->modifyIncidence(item, original, this);
    } else {
        changeId = mChanger->createIncidence(edited, calendar, this);
    }
    if (changeId < 0) {
        offerEditAgain(unsaved, i18nc("@info", "The event could not be saved."));
        return;
    }
    mSaving.insert(changeId, unsaved);
}

void CalendarWorkspace::offerEditAgain(const Unsaved &unsaved, const QString &message)
{
    if (!unsaved.event) {
        showError(message);
        return;
    }
    mFailed = unsaved;
    showError(message + u" "_s + i18nc("@info", "Your changes are kept: choose Edit Again to save them."));
    mMessage->addAction(mEditAgainAction);
}

void CalendarWorkspace::editAgain()
{
    const Unsaved failed = std::exchange(mFailed, Unsaved());
    mMessage->animatedHide();
    if (!failed.event) {
        return;
    }
    if (failed.item >= 0) {
        // Changed again from the event as it is stored now.
        const Akonadi::Item item = mCalendar->item(failed.item);
        const KCalendarCore::Incidence::Ptr stored = item.isValid() && item.hasPayload<KCalendarCore::Incidence::Ptr>()
            ? item.payload<KCalendarCore::Incidence::Ptr>()
            : KCalendarCore::Incidence::Ptr();
        if (stored) {
            const Akonadi::Collection calendar = mCalendar->collection(item.parentCollection().id());
            QPointer<EventEditDialog> dialog = new EventEditDialog(failed.event, false, {}, -1, this);
            prepareEventDialog(dialog, calendar);
            if (dialog->exec() == QDialog::Accepted && dialog) {
                saveEdited(dialog->editedEvent(), item, calendar, stored);
            }
            delete dialog;
            return;
        }
        // Deleted meanwhile: offered as a new event, so the values are still not lost.
    }
    // A new event may go to another calendar; one occurrence changed on its own stays beside its series.
    const bool isNew = failed.item >= 0 || !failed.event->hasRecurrenceId();
    QPointer<EventEditDialog> dialog = isNew ? new EventEditDialog(failed.event, true, writableCalendars(), failed.calendar.id(), this)
                                             : new EventEditDialog(failed.event, false, {}, -1, this);
    prepareEventDialog(dialog, isNew ? Akonadi::Collection() : failed.calendar);
    if (dialog->exec() == QDialog::Accepted && dialog) {
        const Akonadi::Collection calendar = isNew ? dialog->chosenCalendar() : failed.calendar;
        if (calendar.isValid()) {
            saveEdited(dialog->editedEvent(), Akonadi::Item(), calendar);
        }
    }
    delete dialog;
}

void CalendarWorkspace::retimeOccurrence(QDate day, int index, const QDateTime &start, const QDateTime &end)
{
    const MonthModel::Occurrence occurrence = mMonth->occurrencesOn(day).value(index);
    const auto event = occurrence.incidence.dynamicCast<KCalendarCore::Event>();
    if (!event || !start.isValid() || !end.isValid()) {
        return;
    }
    Akonadi::Item item = mCalendar->item(event);
    const Akonadi::Collection collection = mCalendar->collection(item.parentCollection().id());
    const QString title = event->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)") : event->summary();
    if (!item.isValid() || !(collection.rights() & Akonadi::Collection::CanChangeItem)) {
        showError(i18nc("@info %1 is an event title", "“%1” is in a calendar that can only be read, so it was not moved.", title));
        return;
    }
    if (event->recurs()) {
        const Scope scope = askScope(i18nc("@info %1 is an event title", "“%1” repeats. Move only this occurrence, or every time it happens?", title),
                                     i18nc("@title:window", "Move Repeating Event"));
        if (scope == Scope::Cancel) {
            return;
        }
        if (scope == Scope::ThisOccurrence) {
            // Saved beside the series as an exception for that date.
            const KCalendarCore::Event::Ptr exception = RecurrenceEdit::occurrenceException(event, occurrence.start);
            if (!exception) {
                return;
            }
            mChanger->createIncidence(EventTiming::retimed(exception, exception->dtStart(), start, end), collection, this);
            showUndo(i18nc("@info %1 is an event title", "Moved this occurrence of “%1”.", title));
            return;
        }
    }
    // Saved on this computer at once, and sent to the account when it is online.
    item.setPayload<KCalendarCore::Incidence::Ptr>(EventTiming::retimed(event, occurrence.start, start, end));
    mChanger->modifyIncidence(item, event, this);
    showUndo(i18nc("@info %1 is an event title", "Moved “%1”.", title));
}

void CalendarWorkspace::addTypedEvent(const QDateTime &start, const QDateTime &end, const QString &title)
{
    const Akonadi::Collection::List calendars = writableCalendars();
    if (calendars.isEmpty()) {
        showError(i18nc("@info", "There is no calendar to add the event to yet. Add one in Application > Accounts…, or wait for the local copy to load."));
        return;
    }
    // The calendar chosen in the list when it takes new events, else the first, which is Local Calendar.
    const auto chosen = mCalendarView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    Akonadi::Collection target = calendars.constFirst();
    for (const Akonadi::Collection &calendar : calendars) {
        if (calendar.id() == chosen.id()) {
            target = calendar;
        }
    }
    KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
    event->setSummary(title);
    event->setDtStart(start);
    event->setDtEnd(end);
    event->setAllDay(false);
    mChanger->createIncidence(event, target, this);
    showUndo(i18nc("@info %1 is an event title, %2 a calendar", "Added “%1” to %2.", title, target.displayName()));
}

void CalendarWorkspace::goToToday()
{
    showToday();
    mDayView->setFocus(Qt::OtherFocusReason);
}

void CalendarWorkspace::showToday()
{
    const QDate today = QDate::currentDate();
    mChosenDay = today;
    mMonth->setToday(today);
    mYearView->setToday(today);
    setView(View::Day);
}

QStringList CalendarWorkspace::subscriptions() const
{
    return KSharedConfig::openConfig()->group(configGroupName).readEntry("Subscriptions", QStringList());
}

void CalendarWorkspace::subscribeToCalendar()
{
    if (!mSubscription) {
        mSubscription = new CalendarSubscription(this);
        connect(mSubscription, &CalendarSubscription::failed, this, &CalendarWorkspace::showError);
        connect(mSubscription, &CalendarSubscription::checked, this, [this](const QUrl &url, int events) {
            mSubscribedEvents = events;
            mSubscription->subscribe(url, mSubscribedName, mSubscribedMinutes);
        });
        connect(mSubscription, &CalendarSubscription::subscribed, this, [this](const QString &name, const QString &identifier) {
            KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
            QStringList known = group.readEntry("Subscriptions", QStringList());
            known.append(identifier);
            group.writeEntry("Subscriptions", known);
            const QString often = mSubscribedMinutes < 60
                ? i18ncp("@info how often a calendar is fetched", "every minute", "every %1 minutes", mSubscribedMinutes)
                : i18ncp("@info how often a calendar is fetched", "every hour", "every %1 hours", mSubscribedMinutes / 60);
            showNotice(i18ncp("@info %2 is a calendar, %3 how often it is fetched",
                              "Subscribed to %2, with 1 event. It is read-only, is fetched again %3 while online, and stays readable offline.",
                              "Subscribed to %2, with %1 events. It is read-only, is fetched again %3 while online, and stays readable offline.",
                              mSubscribedEvents,
                              name,
                              often));
        });
    }
    QPointer<SubscribeDialog> dialog = new SubscribeDialog(this);
    // A copied calendar link is filled in.
    const QString copied = QGuiApplication::clipboard()->text().trimmed();
    if ((copied.startsWith("webcal"_L1, Qt::CaseInsensitive) || copied.contains(u"ics"_s, Qt::CaseInsensitive))
        && CalendarSubscription::normalized(copied).isValid()) {
        dialog->setAddress(copied);
    }
    if (dialog->exec() != QDialog::Accepted || !dialog) {
        delete dialog;
        return;
    }
    const QUrl url = dialog->url();
    mSubscribedName = dialog->name();
    mSubscribedMinutes = dialog->minutes();
    delete dialog;
    // Fetched once first, so a wrong address is said at once rather than as an empty calendar.
    mMessage->removeAction(mUndoAction);
    mMessage->removeAction(mEditAgainAction);
    mMessage->setMessageType(KMessageWidget::Information);
    mMessage->setText(i18nc("@info %1 is a web address", "Checking %1…", url.toDisplayString()));
    mMessage->animatedShow();
    mSubscription->check(url);
}

void CalendarWorkspace::showCalendarMenu(const QPoint &position)
{
    // From an accordion header's menu the position is outside the rows; the header's calendar is current.
    QModelIndex index = mCalendarView->indexAt(position);
    if (!index.isValid()) {
        index = mCalendarView->currentIndex();
    }
    const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    QMenu menu(this);
    if (collection.isValid()) {
        if (collection.contentMimeTypes().contains(KCalendarCore::Event::eventMimeType())) {
            const QString name = collection.displayName();
            QAction *hide =
                menu.addAction(QIcon::fromTheme(u"view-hidden-symbolic"_s), i18nc("@action:inmenu", "Hide Calendar"), this, [this, collection, name]() {
                    mSources->setCalendarHidden(collection, true);
                    showNotice(i18nc("@info %1 is a calendar", "%1 is hidden. Show it again from View Options > Hidden Calendars.", name));
                });
            hide->setToolTip(i18nc("@info:tooltip", "Leave this calendar out of the list and the views. It keeps syncing."));
        }
        // Every calendar of an account comes from its resource.
        const QString account = collection.resource();
        if (!account.isEmpty()) {
            const QString accountName = accountDisplayName(account);
            QAction *hide = menu.addAction(QIcon::fromTheme(u"view-hidden-symbolic"_s),
                                           i18nc("@action:inmenu %1 is an account", "Hide Account \"%1\"", accountName),
                                           this,
                                           [this, account, accountName]() {
                                               mSources->setAccountHidden(account, true);
                                               showNotice(i18nc("@info %1 is an account",
                                                                "The calendars of %1 are hidden. Show them again from View Options > Hidden Calendars.",
                                                                accountName));
                                           });
            hide->setToolTip(i18nc("@info:tooltip", "Leave every calendar of this account out of the list and the views. The account keeps syncing."));
        }
        menu.addSeparator();
    }
    fillHiddenMenu(menu.addMenu(QIcon::fromTheme(u"view-visible-symbolic"_s), i18nc("@title:menu", "Hidden Calendars")));
    menu.addSeparator();
    if (collection.isValid() && subscriptions().contains(collection.resource())) {
        const QString resource = collection.resource();
        const QString name = collection.displayName();
        menu.addAction(QIcon::fromTheme(u"view-refresh-symbolic"_s), i18nc("@action:inmenu", "Update Now"), this, [resource]() {
            Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(resource);
            if (instance.isValid()) {
                instance.synchronize();
            }
        });
        menu.addAction(QIcon::fromTheme(u"list-remove-symbolic"_s), i18nc("@action:inmenu", "Unsubscribe…"), this, [this, resource, name]() {
            if (KMessageBox::warningContinueCancel(
                    this,
                    i18nc("@info %1 is a calendar", "Unsubscribe from %1? Its events leave this app; the published calendar is not changed.", name),
                    i18nc("@title:window", "Unsubscribe"),
                    KGuiItem(i18nc("@action:button", "Unsubscribe"), u"list-remove"_s))
                != KMessageBox::Continue) {
                return;
            }
            const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(resource);
            if (instance.isValid()) {
                Akonadi::AgentManager::self()->removeInstance(instance);
            }
            KConfigGroup group = KSharedConfig::openConfig()->group(configGroupName);
            QStringList known = group.readEntry("Subscriptions", QStringList());
            known.removeAll(resource);
            group.writeEntry("Subscriptions", known);
            showNotice(i18nc("@info %1 is a calendar", "Unsubscribed from %1.", name));
        });
        menu.addSeparator();
    }
    menu.addAction(QIcon::fromTheme(u"internet-services-symbolic"_s),
                   i18nc("@action:inmenu", "Subscribe to Calendar…"),
                   this,
                   &CalendarWorkspace::subscribeToCalendar);
    menu.exec(mCalendarView->viewport()->mapToGlobal(position));
}

QString CalendarWorkspace::accountDisplayName(const QString &resource)
{
    const Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(resource);
    return instance.isValid() && !instance.name().isEmpty() ? instance.name() : resource;
}

void CalendarWorkspace::fillHiddenMenu(QMenu *menu)
{
    QList<QPair<QString, std::function<void()>>> entries;
    const QSet<QString> accounts = mSources->hiddenAccounts();
    for (const QString &account : accounts) {
        entries.append({i18nc("@action:inmenu %1 is an account", "Account: %1", accountDisplayName(account)), [this, account]() {
                            mSources->setAccountHidden(account, false);
                        }});
    }
    const QSet<Akonadi::Collection::Id> calendars = mSources->hiddenCalendars();
    for (const Akonadi::Collection::Id id : calendars) {
        const Akonadi::Collection collection = mSources->collection(id);
        // A calendar that is gone, or not loaded yet, is listed by ID so it can still be shown again.
        const QString name = collection.isValid() ? collection.displayName() : i18nc("@item a calendar that is not loaded", "Calendar %1", id);
        entries.append({name, [this, id]() {
                            Akonadi::Collection calendar(id);
                            mSources->setCalendarHidden(calendar, false);
                        }});
    }
    std::sort(entries.begin(), entries.end(), [](const auto &left, const auto &right) {
        return QString::localeAwareCompare(left.first, right.first) < 0;
    });
    if (entries.isEmpty()) {
        menu->addAction(i18nc("@item:inmenu", "No hidden calendars"))->setEnabled(false);
        return;
    }
    for (const auto &[text, show] : std::as_const(entries)) {
        QAction *action = menu->addAction(text, this, show);
        action->setToolTip(i18nc("@info:tooltip", "Show again, checked or unchecked as before"));
    }
    menu->addSeparator();
    menu->addAction(i18nc("@action:inmenu", "Show All"), this, [this, accounts, calendars]() {
        for (const QString &account : accounts) {
            mSources->setAccountHidden(account, false);
        }
        for (const Akonadi::Collection::Id id : calendars) {
            mSources->setCalendarHidden(Akonadi::Collection(id), false);
        }
    });
}

void CalendarWorkspace::importIcs()
{
    if (!mImport.pending.isEmpty()) {
        showError(i18nc("@info", "An import is still being added. Try again when it is done."));
        return;
    }
    const Akonadi::Collection::List calendars = writableCalendars();
    if (calendars.isEmpty()) {
        showError(i18nc("@info", "There is no calendar to import into yet. Add one in Application > Accounts…, or wait for the local copy to load."));
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this,
                                                      i18nc("@title:window", "Import .ics File"),
                                                      QString(),
                                                      i18nc("@item:inlistbox file type", "iCalendar files (*.ics *.ical *.ifb)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        showError(i18nc("@info %1 is a file name, %2 the error", "“%1” could not be read: %2", path, file.errorString()));
        return;
    }
    const IcsTransfer::Reading reading = IcsTransfer::read(file.readAll());
    if (!reading.valid) {
        showError(i18nc("@info %1 is a file name", "“%1” is not an iCalendar file.", path));
        return;
    }
    // The calendar chosen in the list, when it takes new events; otherwise the first, which is Local Calendar.
    const auto chosen = mCalendarView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    int current = 0;
    QStringList names;
    for (int i = 0; i < calendars.size(); ++i) {
        names.append(calendars.at(i).displayName());
        if (calendars.at(i).id() == chosen.id()) {
            current = i;
        }
    }
    Akonadi::Collection target = calendars.at(current);
    if (calendars.size() > 1) {
        bool ok = false;
        const QString name =
            QInputDialog::getItem(this, i18nc("@title:window", "Import .ics File"), i18nc("@label:listbox", "Add the events to:"), names, current, false, &ok);
        if (!ok) {
            return;
        }
        target = calendars.at(std::max(0, int(names.indexOf(name))));
    }
    // Only events: what the calendar has is known by event, so nothing is added twice.
    KCalendarCore::Incidence::List events;
    int leftOut = reading.unsupported;
    for (const KCalendarCore::Incidence::Ptr &incidence : reading.incidences) {
        if (incidence->type() == KCalendarCore::IncidenceBase::TypeEvent) {
            events.append(incidence);
        } else {
            ++leftOut;
        }
    }
    QSet<QString> existing;
    const KCalendarCore::Incidence::List present = mCalendar->incidences();
    for (const KCalendarCore::Incidence::Ptr &incidence : present) {
        if (mCalendar->item(incidence).parentCollection().id() == target.id()) {
            existing.insert(incidence->uid());
        }
    }
    const IcsTransfer::Plan plan = IcsTransfer::plan(events, existing);
    mImport = Import{};
    mImport.alreadyThere = plan.alreadyThere;
    mImport.leftOut = leftOut;
    mImport.calendarName = target.displayName();
    if (plan.toAdd.isEmpty()) {
        finishImportStep(-1, false);
        return;
    }
    // Saved on this computer at once, and sent to the account when it is online.
    for (const KCalendarCore::Incidence::Ptr &incidence : plan.toAdd) {
        const int changeId = mChanger->createIncidence(incidence, target, this);
        if (changeId < 0) {
            ++mImport.failed;
        } else {
            mImport.pending.insert(changeId);
        }
    }
    if (mImport.pending.isEmpty()) {
        finishImportStep(-1, false);
    }
}

void CalendarWorkspace::finishImportStep(int changeId, bool added)
{
    if (mImport.pending.remove(changeId)) {
        (added ? mImport.added : mImport.failed) += 1;
    }
    if (!mImport.pending.isEmpty()) {
        return;
    }
    QStringList parts{i18ncp("@info", "Added 1 event to %2.", "Added %1 events to %2.", mImport.added, mImport.calendarName)};
    if (mImport.alreadyThere > 0) {
        parts.append(i18ncp("@info", "1 was there already.", "%1 were there already.", mImport.alreadyThere));
    }
    if (mImport.leftOut > 0) {
        parts.append(i18ncp("@info", "1 task or journal entry was left out.", "%1 tasks or journal entries were left out.", mImport.leftOut));
    }
    if (mImport.failed > 0) {
        parts.append(i18ncp("@info", "1 event could not be added.", "%1 events could not be added.", mImport.failed));
        showError(parts.join(u' '));
    } else {
        showNotice(parts.join(u' '));
    }
}

void CalendarWorkspace::exportIcs()
{
    const auto chosen = mCalendarView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    const bool oneCalendar = chosen.isValid() && chosen.contentMimeTypes().contains(KCalendarCore::Event::eventMimeType());
    KCalendarCore::Incidence::List events;
    const KCalendarCore::Event::List all = mCalendar->events();
    for (const KCalendarCore::Event::Ptr &event : all) {
        if (!oneCalendar || mCalendar->item(event).parentCollection().id() == chosen.id()) {
            events.append(event);
        }
    }
    if (events.isEmpty()) {
        showError(oneCalendar ? i18nc("@info %1 is a calendar", "%1 has no events to export.", chosen.displayName())
                              : i18nc("@info", "There are no events to export."));
        return;
    }
    const QString suggested = (oneCalendar ? chosen.displayName() : i18nc("@item default file name", "calendar")) + u".ics"_s;
    const QString path = QFileDialog::getSaveFileName(this,
                                                      i18nc("@title:window", "Export .ics File"),
                                                      suggested,
                                                      i18nc("@item:inlistbox file type", "iCalendar files (*.ics)"));
    if (path.isEmpty()) {
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(IcsTransfer::write(events)) < 0 || !file.commit()) {
        showError(i18nc("@info %1 is a file name, %2 the error", "“%1” could not be written: %2", path, file.errorString()));
        return;
    }
    showNotice(i18ncp("@info", "Exported 1 event.", "Exported %1 events.", events.size()));
}
} // namespace KMail

#include "moc_calendarworkspace.cpp"
