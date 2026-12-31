/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "tasksworkspace.h"
#include "accounts/localsources.h"
#include "calendar/calendarsources.h"
#include "calendar/eventreminders.h"
#include "calendar/firstdayofweek.h"
#include "taskboardview.h"
#include "taskeditdialog.h"
#include "taskmodel.h"
#include "taskquickentry.h"
#include "tasktabledelegate.h"
#include "tasktablemodel.h"
#include "widgets/columnnavigator.h"
#include "widgets/featureaccordion.h"
#include "widgets/pinnedviews.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/History>
#include <Akonadi/IncidenceChanger>

#include <KConfigGroup>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KSharedConfig>
#include <KStandardGuiItem>

#include <QAction>
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSortFilterProxyModel>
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

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
bool takesTasks(const Akonadi::Collection &collection)
{
    return collection.isValid() && collection.contentMimeTypes().contains(KCalendarCore::Todo::todoMimeType())
        && (collection.rights() & Akonadi::Collection::CanCreateItem);
}
}

TasksWorkspace::TasksWorkspace(QWidget *parent)
    : QWidget(parent)
    , mCalendar(new Akonadi::ETMCalendar(QStringList{KCalendarCore::Todo::todoMimeType()}))
    , mChanger(new Akonadi::IncidenceChanger(this))
    , mListView(new QTreeView(this))
    , mEntry(new QLineEdit(this))
    , mTaskView(new QTreeView(this))
    , mDetails(new QTextBrowser(this))
    , mEditButton(new QPushButton(QIcon::fromTheme(u"document-edit-symbolic"_s), i18nc("@action:button", "Edit…"), this))
    , mDeleteButton(new QPushButton(QIcon::fromTheme(u"edit-delete-symbolic"_s), i18nc("@action:button", "Delete…"), this))
    , mMessage(new KMessageWidget(this))
{
    setObjectName(u"tasksWorkspace"_s);
    // Errors are shown in the workspace, not in dialogs of their own.
    mChanger->setShowDialogsOnError(false);
    mChanger->setDestinationPolicy(Akonadi::IncidenceChanger::DestinationPolicyNeverAsk);
    connect(mChanger,
            &Akonadi::IncidenceChanger::createFinished,
            this,
            [this](int, const Akonadi::Item &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    showError(i18nc("@info %1 is the error message", "The task could not be added: %1", error));
                }
            });
    connect(mChanger,
            &Akonadi::IncidenceChanger::modifyFinished,
            this,
            [this](int, const Akonadi::Item &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    showError(i18nc("@info %1 is the error message", "The task could not be changed: %1", error));
                }
            });
    connect(mChanger,
            &Akonadi::IncidenceChanger::deleteFinished,
            this,
            [this](int, const QList<Akonadi::Item::Id> &, Akonadi::IncidenceChanger::ResultCode result, const QString &error) {
                if (result != Akonadi::IncidenceChanger::ResultCodeSuccess) {
                    showError(i18nc("@info %1 is the error message", "The task could not be deleted: %1", error));
                }
            });

    mSources = new CalendarSources(mCalendar, u"TaskLists"_s, KCalendarCore::Todo::todoMimeType(), this);
    mListView->setObjectName(u"taskLists"_s);
    mListView->setAccessibleName(i18nc("@info:whatsthis", "Task lists"));
    mListView->setModel(mSources->model());
    mListView->header()->setVisible(false);
    // One account at a time under its header, as in Mail (#556).
    mListColumn = FeatureAccordion::column(mListView, this);
    mAccordion = FeatureAccordion::install(mListView, FeatureAccordion::Kind::TaskLists, u"TaskListAccordion"_s);
    connect(mListView->model(), &QAbstractItemModel::rowsInserted, mListView, [this]() {
        mListView->expandAll();
        updateEntry();
    });
    connect(mListView->selectionModel(), &QItemSelectionModel::currentChanged, this, &TasksWorkspace::updateEntry);

    mEntry->setObjectName(u"taskEntry"_s);
    mEntry->setClearButtonEnabled(true);
    connect(mEntry, &QLineEdit::returnPressed, this, &TasksWorkspace::addTask);

    mTasks = new TaskModel(mCalendar, this);
    connect(mTasks, &TaskModel::completionRequested, this, &TasksWorkspace::setCompleted);
    mTaskView->setObjectName(u"taskView"_s);
    mTaskView->setAccessibleName(i18nc("@info:whatsthis", "Tasks"));
    mTaskView->setModel(mTasks);
    mTaskView->setUniformRowHeights(true);
    mTaskView->setAllColumnsShowFocus(true);
    mTaskView->header()->setStretchLastSection(false);
    mTaskView->header()->setSectionResizeMode(TaskModel::TitleColumn, QHeaderView::Stretch);
    mTaskView->header()->setSectionResizeMode(TaskModel::DueColumn, QHeaderView::ResizeToContents);
    // Once the rows are there; the reset comes before they are added.
    connect(mTasks, &TaskModel::rebuilt, this, [this]() {
        // Completed starts closed; the others open.
        for (int row = 0; row < mTasks->rowCount(); ++row) {
            const QModelIndex group = mTasks->index(row, 0);
            mTaskView->setExpanded(group, group.data(TaskModel::GroupRole).toInt() != TaskModel::Completed);
        }
        updateTagFilter();
    });

    mTagFilter = new QComboBox(this);
    mTagFilter->setObjectName(u"taskTagFilter"_s);
    mTagFilter->setAccessibleName(i18nc("@info:whatsthis", "Tag filter"));
    mTagFilter->setToolTip(i18nc("@info:tooltip", "List only the tasks with this tag"));
    connect(mTagFilter, &QComboBox::activated, this, [this](int index) {
        const QString tag = mTagFilter->itemData(index).toString();
        mTasks->setTag(tag);
        mTable->setTag(tag);
    });

    // The same tasks as a table (#128), sortable, with columns to show, hide, move, and resize.
    mTable = new TaskTableModel(
        mCalendar,
        [this](const KCalendarCore::Todo::Ptr &todo) {
            const Akonadi::Item item = mCalendar->item(todo);
            return mCalendar->collection(item.parentCollection().id()).displayName();
        },
        this);
    // Tasks in lists that cannot be changed, such as a subscribed calendar, are read-only.
    mTable->setWritable([this](const KCalendarCore::Todo::Ptr &todo) {
        return writable(todo);
    });
    connect(mTable, &TaskTableModel::todoEdited, this, &TasksWorkspace::saveEdit);

    // Pinned views above the task lists (#564): every task, or the open ones due today, overdue, or with a date.
    mPinned = new PinnedViews(mListColumn);
    mPinned->setObjectName(u"taskPinnedViews"_s);
    mPinned->setAccessibleName(i18nc("@info:whatsthis", "Task views"));
    mPinned->addView(TaskModel::AllTasks,
                     QIcon::fromTheme(u"view-task-symbolic"_s),
                     i18nc("@item pinned task view", "All Tasks"),
                     i18nc("@info:tooltip", "Every task in the shown lists"));
    mPinned->addView(TaskModel::DueToday,
                     QIcon::fromTheme(u"go-jump-today-symbolic"_s),
                     i18nc("@item pinned task view", "Today"),
                     i18nc("@info:tooltip", "Open tasks due today or earlier"));
    mPinned->addView(TaskModel::PastDue,
                     QIcon::fromTheme(u"appointment-missed-symbolic"_s),
                     i18nc("@item pinned task view", "Overdue"),
                     i18nc("@info:tooltip", "Open tasks past their due date"));
    mPinned->addView(TaskModel::Scheduled,
                     QIcon::fromTheme(u"view-calendar-upcoming-events-symbolic"_s),
                     i18nc("@item pinned task view", "Scheduled"),
                     i18nc("@info:tooltip", "Open tasks with a due date"));
    static_cast<QBoxLayout *>(mListColumn->layout())->insertWidget(0, mPinned);
    mPinned->continueInto(mAccordion, mListView);
    const auto applyScope = [this](int id) {
        const auto scope = static_cast<TaskModel::Scope>(id);
        mTasks->setScope(scope);
        // The table, and the board built from it, list the same tasks.
        TaskTableModel::Writable filter;
        if (scope != TaskModel::AllTasks) {
            filter = [this, scope](const KCalendarCore::Todo::Ptr &todo) {
                return TaskModel::inScope(todo, scope, mTasks->today());
            };
        }
        mTable->setFilter(filter);
    };
    connect(mPinned, &PinnedViews::chosen, this, [applyScope](int id) {
        applyScope(id);
        KConfigGroup group = KSharedConfig::openConfig()->group(u"Tasks"_s);
        group.writeEntry("PinnedView", id);
    });
    const auto updateCounts = [this]() {
        for (const TaskModel::Scope scope : {TaskModel::AllTasks, TaskModel::DueToday, TaskModel::PastDue, TaskModel::Scheduled}) {
            mPinned->setCount(scope, mTasks->openCount(scope));
        }
    };
    connect(mTasks, &TaskModel::rebuilt, this, updateCounts);
    // After midnight the table, and the board built from it, filter by the new day too.
    connect(mTasks, &TaskModel::todayChanged, this, [this]() {
        if (mTasks->scope() != TaskModel::AllTasks) {
            mTable->rebuild();
        }
    });
    updateCounts();
    int savedScope = KSharedConfig::openConfig()->group(u"Tasks"_s).readEntry("PinnedView", int(TaskModel::AllTasks));
    if (savedScope < TaskModel::AllTasks || savedScope > TaskModel::Scheduled) {
        savedScope = TaskModel::AllTasks;
    }
    mPinned->choose(savedScope);
    applyScope(savedScope);
    connect(mTable, &QAbstractItemModel::modelAboutToBeReset, this, &TasksWorkspace::keepTableSelection);
    connect(mTable, &QAbstractItemModel::modelReset, this, &TasksWorkspace::restoreTableSelection);
    mTableSort = new QSortFilterProxyModel(this);
    mTableSort->setSourceModel(mTable);
    mTableSort->setSortRole(TaskTableModel::SortRole);
    mTableSort->setSortCaseSensitivity(Qt::CaseInsensitive);
    mTableView = new QTableView(this);
    mTableView->setObjectName(u"taskTable"_s);
    mTableView->setAccessibleName(i18nc("@info:whatsthis", "Tasks as a table"));
    mTableView->setModel(mTableSort);
    mTableView->setSortingEnabled(true);
    mTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    // F2 or typing edits the chosen cell; with several rows chosen, each of them (#514).
    mTableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    mTableView->setEditTriggers(QAbstractItemView::EditKeyPressed | QAbstractItemView::AnyKeyPressed);
    mTableView->setItemDelegate(new TaskTableDelegate(mTableView));
    mTableView->setWordWrap(false);
    mTableView->verticalHeader()->hide();
    QHeaderView *header = mTableView->horizontalHeader();
    header->setSectionsMovable(true);
    header->setStretchLastSection(true);
    header->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(header, &QWidget::customContextMenuRequested, this, &TasksWorkspace::showTableHeaderMenu);
    const QByteArray state = QByteArray::fromBase64(KSharedConfig::openConfig()->group(u"Tasks"_s).readEntry("TableHeader", QByteArray()));
    if (state.isEmpty() || !header->restoreState(state)) {
        mTableView->sortByColumn(TaskTableModel::DueColumn, Qt::AscendingOrder);
        // Start and progress are there to show when wanted.
        header->hideSection(TaskTableModel::StartColumn);
        header->hideSection(TaskTableModel::ProgressColumn);
    }
    connect(header, &QHeaderView::sectionMoved, this, &TasksWorkspace::saveTableLayout);
    connect(header, &QHeaderView::sectionResized, this, &TasksWorkspace::saveTableLayout);
    connect(header, &QHeaderView::sortIndicatorChanged, this, &TasksWorkspace::saveTableLayout);
    connect(mTableView->selectionModel(), &QItemSelectionModel::currentChanged, this, &TasksWorkspace::showTask);
    connect(mTableView, &QTableView::doubleClicked, this, &TasksWorkspace::editCurrent);
    connect(mTaskView->selectionModel(), &QItemSelectionModel::currentChanged, this, &TasksWorkspace::showTask);
    connect(mTaskView, &QTreeView::doubleClicked, this, [this](const QModelIndex &index) {
        if (index.data(TaskModel::TodoRole).value<KCalendarCore::Todo::Ptr>()) {
            editCurrent();
        }
    });

    auto taskColumn = new QWidget(this);
    auto taskLayout = new QVBoxLayout(taskColumn);
    taskLayout->setContentsMargins({});
    auto entryRow = new QHBoxLayout;
    entryRow->addWidget(mEntry, 1);
    entryRow->addWidget(mTagFilter);
    const auto viewButton = [this](const QString &name, const QString &text, const QString &icon) {
        auto button = new QToolButton(this);
        button->setObjectName(name);
        button->setText(text);
        button->setToolTip(text);
        button->setIcon(QIcon::fromTheme(icon));
        button->setCheckable(true);
        button->setAutoRaise(true);
        return button;
    };
    mListButton = viewButton(u"taskViewList"_s, i18nc("@action:button tasks view", "List"), u"view-list-tree-symbolic"_s);
    mTableButton = viewButton(u"taskViewTable"_s, i18nc("@action:button tasks view", "Table"), u"view-list-details-symbolic"_s);
    mBoardButton = viewButton(u"taskViewBoard"_s, i18nc("@action:button tasks view", "Board"), u"view-split-left-right-symbolic"_s);
    connect(mListButton, &QToolButton::clicked, this, [this]() {
        showView(View::List);
    });
    connect(mTableButton, &QToolButton::clicked, this, [this]() {
        showView(View::Table);
    });
    connect(mBoardButton, &QToolButton::clicked, this, [this]() {
        showView(View::Board);
    });

    // The same tasks as a board (#516), in columns by status, priority, or tag.
    mBoard = new TaskBoardView(this);
    connect(mBoard, &TaskBoardView::currentTodoChanged, this, &TasksWorkspace::showTodo);
    connect(mBoard, &TaskBoardView::todoActivated, this, &TasksWorkspace::editCurrent);
    connect(mBoard, &TaskBoardView::moveRequested, this, &TasksWorkspace::moveOnBoard);
    connect(mTable, &QAbstractItemModel::modelReset, this, &TasksWorkspace::fillBoard);
    mBoardGrouping = new QComboBox(this);
    mBoardGrouping->setObjectName(u"taskBoardGrouping"_s);
    mBoardGrouping->setAccessibleName(i18nc("@info:whatsthis", "Board columns"));
    mBoardGrouping->setToolTip(i18nc("@info:tooltip", "What the board's columns are"));
    mBoardGrouping->addItem(i18nc("@item:inlistbox board columns", "By Status"), TaskBoard::groupingName(TaskBoard::Grouping::Status));
    mBoardGrouping->addItem(i18nc("@item:inlistbox board columns", "By Priority"), TaskBoard::groupingName(TaskBoard::Grouping::Priority));
    mBoardGrouping->addItem(i18nc("@item:inlistbox board columns", "By Tag"), TaskBoard::groupingName(TaskBoard::Grouping::Tag));
    mBoardGrouping->setCurrentIndex(std::max(0, mBoardGrouping->findData(KSharedConfig::openConfig()->group(u"Tasks"_s).readEntry("BoardColumns", QString()))));
    connect(mBoardGrouping, &QComboBox::activated, this, [this]() {
        KConfigGroup group = KSharedConfig::openConfig()->group(u"Tasks"_s);
        group.writeEntry("BoardColumns", mBoardGrouping->currentData().toString());
        fillBoard();
    });
    mUndoAction = new QAction(QIcon::fromTheme(u"edit-undo-symbolic"_s), i18nc("@action:button", "Undo"), this);
    connect(mUndoAction, &QAction::triggered, this, [this]() {
        mMessage->animatedHide();
        mChanger->history()->undo(this);
    });
    auto moreButton = new QToolButton(this);
    moreButton->setObjectName(u"tasksMore"_s);
    moreButton->setIcon(QIcon::fromTheme(u"overflow-menu-symbolic"_s));
    moreButton->setText(i18nc("@action:button", "More"));
    moreButton->setToolTip(moreButton->text());
    moreButton->setAutoRaise(true);
    moreButton->setPopupMode(QToolButton::InstantPopup);
    auto moreMenu = new QMenu(moreButton);
    moreMenu->addAction(QIcon::fromTheme(u"document-export-symbolic"_s), i18nc("@action:inmenu", "Export as CSV…"), this, &TasksWorkspace::exportCsv);
    moreMenu->addSeparator();
    moreMenu->addAction(FeatureAccordion::toggleAction(mAccordion, FeatureAccordion::Kind::TaskLists, this));
    moreButton->setMenu(moreMenu);
    entryRow->addWidget(mBoardGrouping);
    entryRow->addWidget(mListButton);
    entryRow->addWidget(mTableButton);
    entryRow->addWidget(mBoardButton);
    entryRow->addWidget(moreButton);
    taskLayout->addLayout(entryRow);
    mTaskViews = new QStackedWidget(taskColumn);
    mTaskViews->addWidget(mTaskView);
    mTaskViews->addWidget(mTableView);
    mTaskViews->addWidget(mBoard);
    taskLayout->addWidget(mTaskViews, 1);
    const QString view = KSharedConfig::openConfig()->group(u"Tasks"_s).readEntry("View", QString());
    showView(view == "table"_L1 ? View::Table : (view == "board"_L1 ? View::Board : View::List));

    mDetails->setObjectName(u"taskDetails"_s);
    mDetails->setOpenLinks(false);
    mDetails->setPlaceholderText(i18nc("@info:placeholder", "Choose a task to see its details."));
    mEditButton->setObjectName(u"taskEdit"_s);
    mDeleteButton->setObjectName(u"taskDelete"_s);
    connect(mEditButton, &QPushButton::clicked, this, &TasksWorkspace::editCurrent);
    connect(mDeleteButton, &QPushButton::clicked, this, &TasksWorkspace::deleteCurrent);
    auto detailColumn = new QWidget(this);
    auto detailLayout = new QVBoxLayout(detailColumn);
    detailLayout->setContentsMargins({});
    detailLayout->addWidget(mDetails, 1);
    auto buttonRow = new QHBoxLayout;
    buttonRow->addWidget(mEditButton);
    buttonRow->addWidget(mDeleteButton);
    buttonRow->addStretch(1);
    detailLayout->addLayout(buttonRow);

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"tasksSplitter"_s);
    splitter->addWidget(mListColumn);
    splitter->addWidget(taskColumn);
    splitter->addWidget(detailColumn);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setStretchFactor(2, 2);

    mMessage->setObjectName(u"tasksMessage"_s);
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setWordWrap(true);
    mMessage->hide();
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(mMessage);
    layout->addWidget(splitter, 1);

    // Task lists > tasks > details, for Left and Right (roadmap M00 item 7).
    auto navigator = new ColumnNavigator(this);
    navigator->setColumns({
        {mListColumn,
         [this]() {
             mListView->setFocus(Qt::OtherFocusReason);
         }},
        // Enter on a task in the list or table moves to its details (#540); the board keeps Enter for editing.
        {taskColumn,
         [this]() {
             mTaskViews->currentWidget()->setFocus(Qt::OtherFocusReason);
         },
         [this](QWidget *target) {
             if ((target != mTaskView && target != mTableView) || !currentTodo()) {
                 return false;
             }
             mDetails->setFocus(Qt::OtherFocusReason);
             return true;
         }},
        {detailColumn,
         [this]() {
             mDetails->setFocus(Qt::OtherFocusReason);
         }},
    });
    // Names for one column at a time, above the columns (#562).
    navigator->setTitles({i18nc("@title:column", "Lists"), i18nc("@title:column", "Tasks"), i18nc("@title:column", "Details")});
    layout->insertWidget(layout->indexOf(splitter), navigator->pathBar(this));

    showTask({});
    updateEntry();
    updateTagFilter();
    // Say what is missing when Local Calendar can't be made (#612).
    connect(LocalSources::self(), &LocalSources::failed, this, [this](LocalSources::Kind kind, const QString &message) {
        if (kind == LocalSources::Kind::Calendar) {
            showError(message);
        }
    });
    // Tasks go to Local Calendar when no other list is chosen (#373).
    LocalSources::self()->ensure(LocalSources::Kind::Calendar);
}

TasksWorkspace::~TasksWorkspace() = default;

void TasksWorkspace::focusPrimaryColumn()
{
    mListView->setFocus(Qt::ShortcutFocusReason);
}

Akonadi::Collection TasksWorkspace::targetList() const
{
    const auto chosen = mListView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    if (takesTasks(chosen)) {
        return chosen;
    }
    const QAbstractItemModel *model = mListView->model();
    // Local Calendar first (#373), then the first list shown that takes tasks.
    const QString local = LocalSources::identifier(LocalSources::Kind::Calendar);
    bool localOnly = !local.isEmpty();
    const std::function<Akonadi::Collection(const QModelIndex &)> first = [&](const QModelIndex &parent) -> Akonadi::Collection {
        for (int row = 0; row < model->rowCount(parent); ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (takesTasks(collection) && mSources->isShown(collection) && (!localOnly || collection.resource() == local)) {
                return collection;
            }
            if (const Akonadi::Collection found = first(index); found.isValid()) {
                return found;
            }
        }
        return {};
    };
    if (const Akonadi::Collection found = first({}); found.isValid()) {
        return found;
    }
    localOnly = false;
    return first({});
}

void TasksWorkspace::updateEntry()
{
    const Akonadi::Collection target = targetList();
    mEntry->setEnabled(target.isValid());
    mEntry->setPlaceholderText(target.isValid()
                                   ? i18nc("@info:placeholder %1 is a task list", "Add a task to %1, such as “Call Ada tomorrow !1”…", target.displayName())
                                   : i18nc("@info:placeholder", "No task list takes new tasks; add a calendar account first"));
    mEntry->setToolTip(
        i18nc("@info:tooltip", "End with a due date such as today, tomorrow, friday, next week, or a date, and a priority: !1 high, !2 medium, !3 low."));
}

void TasksWorkspace::addTask()
{
    // "Call Ada tomorrow !1": a trailing due date and priority are read out of the title (#351).
    const TaskQuickEntry::Entry entry = TaskQuickEntry::parse(mEntry->text(), QDate::currentDate());
    const Akonadi::Collection target = targetList();
    if (entry.title.isEmpty() || !target.isValid()) {
        return;
    }
    KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
    todo->setSummary(entry.title);
    if (entry.due.isValid()) {
        todo->setDtDue(entry.due.startOfDay(), true);
        todo->setAllDay(true);
    }
    todo->setPriority(entry.priority);
    todo->setCreated(QDateTime::currentDateTimeUtc());
    mChanger->createIncidence(todo, target, this);
    mEntry->clear();
}

void TasksWorkspace::setCompleted(const KCalendarCore::Todo::Ptr &todo, bool completed)
{
    Akonadi::Item item = mCalendar->item(todo);
    if (!item.isValid()) {
        return;
    }
    KCalendarCore::Todo::Ptr changed(todo->clone());
    if (completed) {
        // A repeating task moves on to its next occurrence instead.
        changed->setCompleted(QDateTime::currentDateTimeUtc());
    } else {
        changed->setCompleted(false);
    }
    item.setPayload<KCalendarCore::Incidence::Ptr>(changed);
    mChanger->modifyIncidence(item, todo, this);
}

KCalendarCore::Todo::Ptr TasksWorkspace::currentTodo() const
{
    if (mTaskViews->currentWidget() == mBoard) {
        return mBoard->currentTodo();
    }
    const QAbstractItemView *view = mTaskViews->currentWidget() == mTableView ? static_cast<QAbstractItemView *>(mTableView) : mTaskView;
    return view->currentIndex().data(TaskModel::TodoRole).value<KCalendarCore::Todo::Ptr>();
}

void TasksWorkspace::showView(View view)
{
    mListButton->setChecked(view == View::List);
    mTableButton->setChecked(view == View::Table);
    mBoardButton->setChecked(view == View::Board);
    mBoardGrouping->setVisible(view == View::Board);
    QString name = u"list"_s;
    switch (view) {
    case View::List:
        mTaskViews->setCurrentWidget(mTaskView);
        showTask(mTaskView->currentIndex());
        break;
    case View::Table:
        name = u"table"_s;
        mTaskViews->setCurrentWidget(mTableView);
        showTask(mTableView->currentIndex());
        break;
    case View::Board:
        name = u"board"_s;
        mTaskViews->setCurrentWidget(mBoard);
        fillBoard();
        break;
    }
    KConfigGroup group = KSharedConfig::openConfig()->group(u"Tasks"_s);
    group.writeEntry("View", name);
}

void TasksWorkspace::fillBoard()
{
    if (!mTaskViews || mTaskViews->currentWidget() != mBoard) {
        return;
    }
    // The table's tasks: the same tasks, with the tag filter applied.
    KCalendarCore::Todo::List todos;
    for (int row = 0, rows = mTable->rowCount(); row < rows; ++row) {
        if (const auto todo = mTable->index(row, 0).data(TaskTableModel::TodoRole).value<KCalendarCore::Todo::Ptr>()) {
            todos.append(todo);
        }
    }
    mBoard->setColumns(TaskBoard::columns(todos, TaskBoard::groupingNamed(mBoardGrouping->currentData().toString())),
                       [this](const KCalendarCore::Todo::Ptr &todo) {
                           return writable(todo);
                       });
}

void TasksWorkspace::moveOnBoard(const KCalendarCore::Todo::Ptr &todo, const QString &from, const QString &to)
{
    if (!writable(todo)) {
        return;
    }
    const KCalendarCore::Todo::Ptr changed = TaskBoard::moved(todo, TaskBoard::groupingNamed(mBoardGrouping->currentData().toString()), from, to);
    if (!changed) {
        return;
    }
    saveEdit(todo, changed);
    const QString title = todo->summary().isEmpty() ? i18nc("@item a task without a title", "(No title)") : todo->summary();
    showUndo(i18nc("@info %1 is a task", "Moved “%1”.", title));
}

bool TasksWorkspace::writable(const KCalendarCore::Todo::Ptr &todo) const
{
    const Akonadi::Item item = mCalendar->item(todo);
    return item.isValid() && (mCalendar->collection(item.parentCollection().id()).rights() & Akonadi::Collection::CanChangeItem);
}

void TasksWorkspace::showTableHeaderMenu(const QPoint &position)
{
    QHeaderView *header = mTableView->horizontalHeader();
    QMenu menu(this);
    for (int column = 0; column < mTable->columnCount(); ++column) {
        QAction *action = menu.addAction(mTable->headerData(column, Qt::Horizontal).toString());
        action->setCheckable(true);
        action->setChecked(!header->isSectionHidden(column));
        // The title stays, so a row always says which task it is.
        action->setEnabled(column != TaskTableModel::TitleColumn);
        connect(action, &QAction::toggled, this, [this, header, column](bool shown) {
            header->setSectionHidden(column, !shown);
            saveTableLayout();
        });
    }
    menu.exec(header->viewport()->mapToGlobal(position));
}

void TasksWorkspace::saveTableLayout()
{
    KConfigGroup group = KSharedConfig::openConfig()->group(u"Tasks"_s);
    group.writeEntry("TableHeader", mTableView->horizontalHeader()->saveState().toBase64());
}

void TasksWorkspace::saveEdit(const KCalendarCore::Todo::Ptr &original, const KCalendarCore::Todo::Ptr &changed)
{
    Akonadi::Item item = mCalendar->item(original);
    if (!item.isValid()) {
        return;
    }
    // Saved on this computer at once, and sent to the account when it is online.
    item.setPayload<KCalendarCore::Incidence::Ptr>(changed);
    mChanger->modifyIncidence(item, original, this);
}

void TasksWorkspace::keepTableSelection()
{
    mKeptRows.clear();
    const QModelIndexList rows = mTableView->selectionModel()->selectedRows();
    for (const QModelIndex &row : rows) {
        if (const auto todo = row.data(TaskTableModel::TodoRole).value<KCalendarCore::Todo::Ptr>()) {
            mKeptRows.append(todo->uid());
        }
    }
    const QModelIndex current = mTableView->currentIndex();
    const auto todo = current.data(TaskTableModel::TodoRole).value<KCalendarCore::Todo::Ptr>();
    mKeptCurrent = todo ? todo->uid() : QString();
    mKeptColumn = current.isValid() ? current.column() : 0;
}

void TasksWorkspace::restoreTableSelection()
{
    if (mKeptRows.isEmpty() && mKeptCurrent.isEmpty()) {
        return;
    }
    QItemSelectionModel *selection = mTableView->selectionModel();
    QItemSelection rows;
    QModelIndex current;
    for (int row = 0, count = mTableSort->rowCount(); row < count; ++row) {
        const QModelIndex index = mTableSort->index(row, 0);
        const auto todo = index.data(TaskTableModel::TodoRole).value<KCalendarCore::Todo::Ptr>();
        if (!todo) {
            continue;
        }
        if (mKeptRows.contains(todo->uid())) {
            rows.select(index, index.siblingAtColumn(mTableSort->columnCount() - 1));
        }
        if (todo->uid() == mKeptCurrent) {
            current = index.siblingAtColumn(mKeptColumn);
        }
    }
    if (current.isValid()) {
        selection->setCurrentIndex(current, QItemSelectionModel::NoUpdate);
    }
    selection->select(rows, QItemSelectionModel::ClearAndSelect);
    mKeptRows.clear();
    mKeptCurrent.clear();
}

void TasksWorkspace::exportCsv()
{
    const QString path =
        QFileDialog::getSaveFileName(this, i18nc("@title:window", "Export Tasks"), u"tasks.csv"_s, i18nc("@item:inlistbox", "CSV files (*.csv)"));
    if (path.isEmpty()) {
        return;
    }
    // The shown columns, in the order they are shown.
    QHeaderView *header = mTableView->horizontalHeader();
    QList<int> columns;
    for (int visual = 0; visual < header->count(); ++visual) {
        const int column = header->logicalIndex(visual);
        if (!header->isSectionHidden(column)) {
            columns.append(column);
        }
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(TaskTableModel::toCsv(mTableSort, columns).toUtf8()) < 0 || !file.commit()) {
        showError(i18nc("@info %1 is the error message", "The tasks could not be exported: %1", file.errorString()));
    }
}

void TasksWorkspace::editCurrent()
{
    const KCalendarCore::Todo::Ptr todo = currentTodo();
    if (!todo) {
        return;
    }
    Akonadi::Item item = mCalendar->item(todo);
    if (!item.isValid()) {
        return;
    }
    QPointer<TaskEditDialog> dialog = new TaskEditDialog(todo, this);
    dialog->setFirstDayOfWeek(FirstDayOfWeek::chosen());
    if (dialog->exec() == QDialog::Accepted && dialog) {
        item.setPayload<KCalendarCore::Incidence::Ptr>(dialog->editedTodo());
        mChanger->modifyIncidence(item, todo, this);
    }
    delete dialog;
}

void TasksWorkspace::deleteCurrent()
{
    const KCalendarCore::Todo::Ptr todo = currentTodo();
    if (!todo) {
        return;
    }
    const Akonadi::Item item = mCalendar->item(todo);
    if (!item.isValid()) {
        return;
    }
    if (KMessageBox::warningContinueCancel(this,
                                           i18nc("@info %1 is a task title", "Delete the task “%1”?", todo->summary()),
                                           i18nc("@title:window", "Delete Task"),
                                           KStandardGuiItem::del())
        != KMessageBox::Continue) {
        return;
    }
    mChanger->deleteIncidence(item, this);
}

QString TasksWorkspace::detailsHtml(const KCalendarCore::Todo::Ptr &todo, const QString &listName)
{
    if (!todo) {
        return {};
    }
    const auto row = [](const QString &label, const QString &value) {
        return u"<p><b>"_s + label.toHtmlEscaped() + u"</b> "_s + value.toHtmlEscaped() + u"</p>"_s;
    };
    QString html = u"<h3>"_s + (todo->summary().isEmpty() ? i18nc("@item a task without a title", "(No title)") : todo->summary()).toHtmlEscaped() + u"</h3>"_s;
    if (todo->isCompleted()) {
        html += row(i18nc("@label task state", "State:"),
                    todo->hasCompletedDate()
                        ? i18nc("@info", "Completed on %1", QLocale().toString(todo->completed().toTimeZone(QTimeZone::systemTimeZone()), QLocale::LongFormat))
                        : i18nc("@info", "Completed"));
    }
    if (todo->hasDueDate()) {
        html += row(i18nc("@label", "Due:"),
                    todo->allDay() ? QLocale().toString(todo->dtDue().date(), QLocale::LongFormat)
                                   : QLocale().toString(todo->dtDue().toTimeZone(QTimeZone::systemTimeZone()), QLocale::LongFormat));
    }
    if (todo->priority() > 0) {
        const QString priority = todo->priority() <= 3 ? i18nc("@item task priority", "High")
            : todo->priority() <= 6                    ? i18nc("@item task priority", "Medium")
                                                       : i18nc("@item task priority", "Low");
        html += row(i18nc("@label", "Priority:"), priority);
    }
    if (!todo->categories().isEmpty()) {
        html += row(i18nc("@label", "Tags:"), todo->categories().join(u", "_s));
    }
    if (const std::optional<int> reminder = EventReminders::offsetOf(todo); !reminder) {
        html += row(i18nc("@label", "Reminder:"), i18nc("@info more than one reminder, or one at a fixed time", "Set"));
    } else if (*reminder != EventReminders::none) {
        html += row(i18nc("@label", "Reminder:"), TaskEditDialog::describeReminder(*reminder, todo->allDay()));
    }
    if (todo->recurs()) {
        html += row(i18nc("@label", "Repeats:"), i18nc("@info", "Yes; completing it moves it to the next time"));
    }
    if (!listName.isEmpty()) {
        html += row(i18nc("@label", "List:"), listName);
    }
    if (!todo->description().isEmpty()) {
        // Shown as plain text: nothing in a task loads or runs.
        const QString notes = todo->descriptionIsRich() ? QTextDocumentFragment::fromHtml(todo->description()).toPlainText() : todo->description();
        html += u"<p style=\"white-space: pre-wrap\">"_s + notes.toHtmlEscaped() + u"</p>"_s;
    }
    return html;
}

void TasksWorkspace::showTask(const QModelIndex &index)
{
    showTodo(index.data(TaskModel::TodoRole).value<KCalendarCore::Todo::Ptr>());
}

void TasksWorkspace::showTodo(const KCalendarCore::Todo::Ptr &todo)
{
    mEditButton->setEnabled(todo != nullptr);
    mDeleteButton->setEnabled(todo != nullptr);
    if (!todo) {
        mDetails->clear();
        return;
    }
    const Akonadi::Item item = mCalendar->item(todo);
    const Akonadi::Collection collection = mCalendar->collection(item.parentCollection().id());
    mDetails->setHtml(detailsHtml(todo, collection.isValid() ? collection.displayName() : QString()));
}

void TasksWorkspace::updateTagFilter()
{
    const QStringList tags = mTasks->tags();
    const QString current = mTasks->tag();
    if (!current.isEmpty() && !tags.contains(current, Qt::CaseInsensitive)) {
        // No task has the tag any more; listing every task comes back here.
        mTasks->setTag(QString());
        return;
    }
    const QSignalBlocker blocker(mTagFilter);
    mTagFilter->clear();
    mTagFilter->addItem(i18nc("@item:inlistbox no tag filter", "All Tags"), QString());
    int chosen = 0;
    for (const QString &tag : tags) {
        mTagFilter->addItem(QIcon::fromTheme(u"tag-symbolic"_s), tag, tag);
        if (tag.compare(current, Qt::CaseInsensitive) == 0) {
            chosen = mTagFilter->count() - 1;
        }
    }
    mTagFilter->setCurrentIndex(chosen);
    mTagFilter->setVisible(!tags.isEmpty());
}

void TasksWorkspace::showError(const QString &message)
{
    mMessage->removeAction(mUndoAction);
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setText(message);
    mMessage->animatedShow();
}

void TasksWorkspace::showUndo(const QString &message)
{
    mMessage->removeAction(mUndoAction);
    mMessage->addAction(mUndoAction);
    mMessage->setMessageType(KMessageWidget::Information);
    mMessage->setText(message);
    mMessage->animatedShow();
}
} // namespace KMail

#include "moc_tasksworkspace.cpp"
