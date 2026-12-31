/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "taskmodel.h"

#include <KLocalizedString>

#include <QFont>
#include <QLocale>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QDate dueDay(const KCalendarCore::Todo::Ptr &todo)
{
    const QDateTime due = todo->dtDue();
    return todo->allDay() ? due.date() : due.toTimeZone(QTimeZone::systemTimeZone()).date();
}

/** Priority 1 is the highest and 9 the lowest; 0 means none and sorts last. */
int priorityRank(const KCalendarCore::Todo::Ptr &todo)
{
    return todo->priority() == 0 ? 10 : todo->priority();
}

QString dueText(const KCalendarCore::Todo::Ptr &todo, TaskModel::Group group)
{
    if (group == TaskModel::Completed) {
        return todo->hasCompletedDate() ? i18nc("@item when a task was completed",
                                                "Done %1",
                                                QLocale().toString(todo->completed().toTimeZone(QTimeZone::systemTimeZone()).date(), QLocale::ShortFormat))
                                        : i18nc("@item task state", "Done");
    }
    if (!todo->hasDueDate()) {
        return {};
    }
    const QString date = QLocale().toString(dueDay(todo), QLocale::ShortFormat);
    if (todo->allDay()) {
        return date;
    }
    return i18nc("@item due date and time",
                 "%1, %2",
                 date,
                 QLocale().toString(todo->dtDue().toTimeZone(QTimeZone::systemTimeZone()).time(), QLocale::ShortFormat));
}
}

TaskModel::TaskModel(const KCalendarCore::Calendar::Ptr &calendar, QObject *parent)
    : QStandardItemModel(parent)
    , mCalendar(calendar)
    , mToday(QDate::currentDate())
    , mMidnightTimer(new QTimer(this))
{
    mRebuildTimer.setSingleShot(true);
    mRebuildTimer.setInterval(0);
    connect(&mRebuildTimer, &QTimer::timeout, this, &TaskModel::rebuild);
    // Today and Overdue, and the pinned views' counts, move on with the day.
    mMidnightTimer->setObjectName(u"taskMidnightTimer"_s);
    mMidnightTimer->setSingleShot(true);
    connect(mMidnightTimer, &QTimer::timeout, this, [this]() {
        rebuild();
        scheduleMidnight();
    });
    if (mCalendar) {
        mCalendar->registerObserver(this);
    }
    rebuild();
    scheduleMidnight();
}

TaskModel::~TaskModel()
{
    if (mCalendar) {
        mCalendar->unregisterObserver(this);
    }
}

void TaskModel::setToday(QDate today)
{
    mToday = today;
    mFixedToday = true;
    mMidnightTimer->stop();
    rebuild();
}

void TaskModel::scheduleMidnight()
{
    if (mFixedToday) {
        return;
    }
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime midnight(now.date().addDays(1), QTime(0, 0, 1));
    mMidnightTimer->start(static_cast<int>(std::max<qint64>(1000, now.msecsTo(midnight))));
}

TaskModel::Group TaskModel::groupOf(const KCalendarCore::Todo::Ptr &todo, QDate today)
{
    if (todo->isCompleted()) {
        return Completed;
    }
    if (!todo->hasDueDate()) {
        return NoDueDate;
    }
    const QDate due = dueDay(todo);
    if (due < today) {
        return Overdue;
    }
    return due == today ? Today : Upcoming;
}

QString TaskModel::groupName(Group group)
{
    switch (group) {
    case Overdue:
        return i18nc("@title task group", "Overdue");
    case Today:
        return i18nc("@title task group", "Today");
    case Upcoming:
        return i18nc("@title task group", "Upcoming");
    case NoDueDate:
        return i18nc("@title task group", "No Due Date");
    case Completed:
        return i18nc("@title task group", "Completed");
    }
    return {};
}

int TaskModel::taskCount() const
{
    return mTasks;
}

void TaskModel::setTag(const QString &tag)
{
    if (tag == mTag) {
        return;
    }
    mTag = tag;
    rebuild();
}

QString TaskModel::tag() const
{
    return mTag;
}

bool TaskModel::inScope(const KCalendarCore::Todo::Ptr &todo, Scope scope, QDate today)
{
    const Group group = groupOf(todo, today);
    switch (scope) {
    case AllTasks:
        return true;
    case DueToday:
        return group == Overdue || group == Today;
    case PastDue:
        return group == Overdue;
    case Scheduled:
        return group == Overdue || group == Today || group == Upcoming;
    }
    return true;
}

void TaskModel::setScope(Scope scope)
{
    if (scope == mScope) {
        return;
    }
    mScope = scope;
    rebuild();
}

TaskModel::Scope TaskModel::scope() const
{
    return mScope;
}

int TaskModel::openCount(Scope scope) const
{
    if (!mCalendar) {
        return 0;
    }
    const KCalendarCore::Todo::List todos = mCalendar->todos();
    return int(std::count_if(todos.cbegin(), todos.cend(), [this, scope](const KCalendarCore::Todo::Ptr &todo) {
        return !todo->isCompleted() && inScope(todo, scope, mToday);
    }));
}

QDate TaskModel::today() const
{
    return mToday;
}

QStringList TaskModel::tags() const
{
    QStringList all;
    if (!mCalendar) {
        return all;
    }
    const KCalendarCore::Todo::List todos = mCalendar->todos();
    for (const KCalendarCore::Todo::Ptr &todo : todos) {
        const QStringList categories = todo->categories();
        for (const QString &category : categories) {
            const QString trimmed = category.trimmed();
            if (!trimmed.isEmpty()) {
                all.append(trimmed);
            }
        }
    }
    // Ignoring case, then capitals first, so the same spelling of a tag is shown whatever the tasks' order.
    std::sort(all.begin(), all.end(), [](const QString &left, const QString &right) {
        const int ignoringCase = left.compare(right, Qt::CaseInsensitive);
        return ignoringCase != 0 ? ignoringCase < 0 : left < right;
    });
    QStringList result;
    for (const QString &tag : std::as_const(all)) {
        if (result.isEmpty() || result.constLast().compare(tag, Qt::CaseInsensitive) != 0) {
            result.append(tag);
        }
    }
    return result;
}

void TaskModel::rebuild()
{
    mRebuildTimer.stop();
    if (!mFixedToday) {
        mToday = QDate::currentDate();
    }
    if (mToday != mBuiltToday) {
        const bool first = !mBuiltToday.isValid();
        mBuiltToday = mToday;
        if (!first) {
            Q_EMIT todayChanged(mToday);
        }
    }
    clear();
    setColumnCount(ColumnCount);
    setHorizontalHeaderLabels({i18nc("@title:column", "Task"), i18nc("@title:column", "Due")});
    mTasks = 0;
    if (!mCalendar) {
        Q_EMIT rebuilt();
        return;
    }
    KCalendarCore::Todo::List todos = mCalendar->todos();
    if (!mTag.isEmpty()) {
        todos.erase(std::remove_if(todos.begin(),
                                   todos.end(),
                                   [this](const KCalendarCore::Todo::Ptr &todo) {
                                       const QStringList categories = todo->categories();
                                       return std::none_of(categories.cbegin(), categories.cend(), [this](const QString &category) {
                                           return category.trimmed().compare(mTag, Qt::CaseInsensitive) == 0;
                                       });
                                   }),
                    todos.end());
    }
    if (mScope != AllTasks) {
        todos.erase(std::remove_if(todos.begin(),
                                   todos.end(),
                                   [this](const KCalendarCore::Todo::Ptr &todo) {
                                       return !inScope(todo, mScope, mToday);
                                   }),
                    todos.end());
    }
    std::sort(todos.begin(), todos.end(), [this](const KCalendarCore::Todo::Ptr &left, const KCalendarCore::Todo::Ptr &right) {
        const Group leftGroup = groupOf(left, mToday);
        const Group rightGroup = groupOf(right, mToday);
        if (leftGroup != rightGroup) {
            return leftGroup < rightGroup;
        }
        if (leftGroup == Completed) {
            return left->completed() > right->completed();
        }
        if (left->hasDueDate() && right->hasDueDate() && left->dtDue() != right->dtDue()) {
            return left->dtDue() < right->dtDue();
        }
        if (priorityRank(left) != priorityRank(right)) {
            return priorityRank(left) < priorityRank(right);
        }
        return left->summary().localeAwareCompare(right->summary()) < 0;
    });

    QStandardItem *groupItem = nullptr;
    int currentGroup = -1;
    for (const KCalendarCore::Todo::Ptr &todo : std::as_const(todos)) {
        const Group group = groupOf(todo, mToday);
        if (group != currentGroup) {
            currentGroup = group;
            groupItem = new QStandardItem(groupName(group));
            groupItem->setData(static_cast<int>(group), GroupRole);
            groupItem->setEditable(false);
            QFont font = groupItem->font();
            font.setBold(true);
            groupItem->setFont(font);
            auto countItem = new QStandardItem;
            countItem->setEditable(false);
            appendRow({groupItem, countItem});
        }
        auto title = new QStandardItem(todo->summary().isEmpty() ? i18nc("@item a task without a title", "(No title)") : todo->summary());
        title->setEditable(false);
        title->setCheckable(true);
        title->setCheckState(todo->isCompleted() ? Qt::Checked : Qt::Unchecked);
        auto due = new QStandardItem(dueText(todo, group));
        due->setEditable(false);
        if (group == Overdue) {
            due->setData(i18nc("@info:tooltip", "Overdue"), Qt::ToolTipRole);
        }
        for (QStandardItem *item : {title, due}) {
            item->setData(QVariant::fromValue(todo), TodoRole);
        }
        groupItem->appendRow({title, due});
        ++mTasks;
    }
    for (int row = 0; row < rowCount(); ++row) {
        item(row, DueColumn)->setText(i18ncp("@item task group size", "1 task", "%1 tasks", item(row, TitleColumn)->rowCount()));
    }
    Q_EMIT rebuilt();
}

bool TaskModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role == Qt::CheckStateRole) {
        const auto todo = index.data(TodoRole).value<KCalendarCore::Todo::Ptr>();
        if (todo) {
            // The box follows the calendar once the change is saved.
            Q_EMIT completionRequested(todo, value.value<Qt::CheckState>() == Qt::Checked);
            return true;
        }
    }
    return QStandardItemModel::setData(index, value, role);
}

void TaskModel::calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRebuildTimer.start();
}

void TaskModel::calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRebuildTimer.start();
}

void TaskModel::calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar)
{
    Q_UNUSED(incidence)
    Q_UNUSED(calendar)
    mRebuildTimer.start();
}
} // namespace KMail

#include "moc_taskmodel.cpp"
