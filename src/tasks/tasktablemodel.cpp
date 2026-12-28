/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "tasktablemodel.h"

#include <KLocalizedString>

#include <QLocale>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QString dateText(const QDateTime &time, bool allDay)
{
    if (!time.isValid()) {
        return {};
    }
    const QDateTime local = time.toTimeZone(QTimeZone::systemTimeZone());
    return allDay ? QLocale().toString(time.date(), QLocale::ShortFormat) : QLocale().toString(local, QLocale::ShortFormat);
}

/** The day @p time falls on here; an all-day date is the same everywhere. */
QDate localDate(const QDateTime &time, bool allDay)
{
    return allDay ? time.date() : time.toTimeZone(QTimeZone::systemTimeZone()).date();
}

QString priorityText(int priority)
{
    if (priority == 0) {
        return {};
    }
    if (priority <= 4) {
        return i18nc("@item task priority", "High");
    }
    if (priority == 5) {
        return i18nc("@item task priority", "Medium");
    }
    return i18nc("@item task priority", "Low");
}

bool inProgress(const KCalendarCore::Todo::Ptr &todo)
{
    return todo->percentComplete() > 0 || todo->status() == KCalendarCore::Incidence::StatusInProcess;
}

/** Work under way first, then waiting, cancelled, and finished. */
int statusRank(const KCalendarCore::Todo::Ptr &todo)
{
    if (todo->isCompleted()) {
        return 3;
    }
    if (todo->status() == KCalendarCore::Incidence::StatusCanceled) {
        return 2;
    }
    return inProgress(todo) ? 0 : 1;
}

/** Sets @p date on @p todo as its due or start date, keeping the time of a task that has one. */
void setDate(const KCalendarCore::Todo::Ptr &todo, bool due, QDate date)
{
    if (!date.isValid()) {
        if (due) {
            todo->setDtDue(QDateTime());
        } else {
            todo->setDtStart(QDateTime());
        }
        return;
    }
    const bool timed = !todo->allDay() && (todo->hasDueDate() || todo->hasStartDate());
    QDateTime time = date.startOfDay();
    if (timed) {
        // The date's own time, or else the other date's.
        const QDateTime own = due ? todo->dtDue() : todo->dtStart();
        const QDateTime existing = own.isValid() ? own : (due ? todo->dtStart() : todo->dtDue());
        time = QDateTime(date, existing.time(), existing.timeZone());
    }
    if (due) {
        todo->setDtDue(time, true);
    } else {
        todo->setDtStart(time);
    }
    todo->setAllDay(!timed);
}

QString csvField(QString text)
{
    if (text.contains(u',') || text.contains(u'"') || text.contains(u'\n') || text.contains(u'\r')) {
        text.replace(u'"', u"\"\""_s);
        return u'"' + text + u'"';
    }
    return text;
}
}

TaskTableModel::TaskTableModel(const KCalendarCore::Calendar::Ptr &calendar, const ListName &listName, QObject *parent)
    : QAbstractTableModel(parent)
    , mCalendar(calendar)
    , mListName(listName)
{
    mRebuildTimer.setSingleShot(true);
    mRebuildTimer.setInterval(0);
    connect(&mRebuildTimer, &QTimer::timeout, this, &TaskTableModel::rebuild);
    if (mCalendar) {
        mCalendar->registerObserver(this);
    }
    rebuild();
}

TaskTableModel::~TaskTableModel()
{
    if (mCalendar) {
        mCalendar->unregisterObserver(this);
    }
}

void TaskTableModel::setTag(const QString &tag)
{
    if (tag == mTag) {
        return;
    }
    mTag = tag;
    rebuild();
}

void TaskTableModel::setWritable(const Writable &writable)
{
    mWritable = writable;
}

void TaskTableModel::setFilter(const Writable &filter)
{
    mFilter = filter;
    rebuild();
}

void TaskTableModel::rebuild()
{
    mRebuildTimer.stop();
    beginResetModel();
    mTodos = mCalendar ? mCalendar->todos() : KCalendarCore::Todo::List();
    if (!mTag.isEmpty()) {
        mTodos.erase(std::remove_if(mTodos.begin(),
                                    mTodos.end(),
                                    [this](const KCalendarCore::Todo::Ptr &todo) {
                                        const QStringList categories = todo->categories();
                                        return std::none_of(categories.cbegin(), categories.cend(), [this](const QString &category) {
                                            return category.trimmed().compare(mTag, Qt::CaseInsensitive) == 0;
                                        });
                                    }),
                     mTodos.end());
    }
    if (mFilter) {
        mTodos.erase(std::remove_if(mTodos.begin(),
                                    mTodos.end(),
                                    [this](const KCalendarCore::Todo::Ptr &todo) {
                                        return !mFilter(todo);
                                    }),
                     mTodos.end());
    }
    // A stable order until the view sorts.
    std::sort(mTodos.begin(), mTodos.end(), [](const KCalendarCore::Todo::Ptr &left, const KCalendarCore::Todo::Ptr &right) {
        return left->summary().localeAwareCompare(right->summary()) < 0;
    });
    endResetModel();
}

int TaskTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(mTodos.size());
}

int TaskTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

TaskTableModel::Status TaskTableModel::statusOf(const KCalendarCore::Todo::Ptr &todo)
{
    if (todo->isCompleted()) {
        return Completed;
    }
    if (todo->status() == KCalendarCore::Incidence::StatusCanceled) {
        return Cancelled;
    }
    return inProgress(todo) ? InProgress : NeedsAction;
}

void TaskTableModel::setStatus(const KCalendarCore::Todo::Ptr &todo, Status status)
{
    switch (status) {
    case NeedsAction:
        todo->setCompleted(false);
        todo->setPercentComplete(0);
        todo->setStatus(KCalendarCore::Incidence::StatusNeedsAction);
        break;
    case InProgress:
        todo->setCompleted(false);
        todo->setStatus(KCalendarCore::Incidence::StatusInProcess);
        break;
    case Completed:
        todo->setCompleted(QDateTime::currentDateTimeUtc());
        break;
    case Cancelled:
        todo->setCompleted(false);
        todo->setStatus(KCalendarCore::Incidence::StatusCanceled);
        break;
    }
}

QString TaskTableModel::statusText(const KCalendarCore::Todo::Ptr &todo)
{
    if (todo->isCompleted()) {
        return i18nc("@item task status", "Completed");
    }
    if (todo->status() == KCalendarCore::Incidence::StatusCanceled) {
        return i18nc("@item task status", "Cancelled");
    }
    if (inProgress(todo)) {
        return i18nc("@item task status", "In progress");
    }
    return i18nc("@item task status", "Needs action");
}

QVariant TaskTableModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const KCalendarCore::Todo::Ptr todo = mTodos.at(index.row());
    if (role == TodoRole) {
        return QVariant::fromValue(todo);
    }
    if (role == Qt::EditRole) {
        switch (index.column()) {
        case TitleColumn:
            return todo->summary();
        case StatusColumn:
            return statusOf(todo);
        case DueColumn:
            return todo->hasDueDate() ? localDate(todo->dtDue(), todo->allDay()) : QDate();
        case StartColumn:
            return todo->hasStartDate() ? localDate(todo->dtStart(), todo->allDay()) : QDate();
        case PriorityColumn:
            return todo->priority();
        case ProgressColumn:
            return todo->percentComplete();
        case TagsColumn:
            return todo->categories().join(u", "_s);
        }
        return {};
    }
    if (role != Qt::DisplayRole && role != SortRole && role != Qt::ToolTipRole) {
        return {};
    }
    const bool sort = role == SortRole;
    switch (index.column()) {
    case TitleColumn:
        return todo->summary().isEmpty() ? i18nc("@item a task without a title", "(No title)") : todo->summary();
    case StatusColumn:
        if (sort) {
            return statusRank(todo);
        }
        return statusText(todo);
    case DueColumn:
        if (sort) {
            return todo->hasDueDate() ? todo->dtDue() : QDateTime();
        }
        return todo->hasDueDate() ? dateText(todo->dtDue(), todo->allDay()) : QString();
    case StartColumn:
        if (sort) {
            return todo->hasStartDate() ? todo->dtStart() : QDateTime();
        }
        return todo->hasStartDate() ? dateText(todo->dtStart(), todo->allDay()) : QString();
    case PriorityColumn:
        if (sort) {
            // 1 is the highest; none sorts after the lowest.
            return todo->priority() == 0 ? 10 : todo->priority();
        }
        return priorityText(todo->priority());
    case ProgressColumn:
        if (sort) {
            return todo->percentComplete();
        }
        return i18nc("@item task progress", "%1%", todo->percentComplete());
    case TagsColumn:
        return QLocale().createSeparatedList(todo->categories());
    case ListColumn:
        return mListName ? mListName(todo) : QString();
    }
    return {};
}

QVariant TaskTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QAbstractTableModel::headerData(section, orientation, role);
    }
    switch (section) {
    case TitleColumn:
        return i18nc("@title:column", "Task");
    case StatusColumn:
        return i18nc("@title:column", "Status");
    case DueColumn:
        return i18nc("@title:column", "Due");
    case StartColumn:
        return i18nc("@title:column", "Start");
    case PriorityColumn:
        return i18nc("@title:column", "Priority");
    case ProgressColumn:
        return i18nc("@title:column", "Progress");
    case TagsColumn:
        return i18nc("@title:column", "Tags");
    case ListColumn:
        return i18nc("@title:column", "List");
    }
    return {};
}

Qt::ItemFlags TaskTableModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags result = QAbstractTableModel::flags(index);
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid) || index.column() == ListColumn) {
        return result;
    }
    if (!mWritable || mWritable(mTodos.at(index.row()))) {
        result |= Qt::ItemIsEditable;
    }
    return result;
}

bool TaskTableModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role != Qt::EditRole || !(flags(index) & Qt::ItemIsEditable)) {
        return false;
    }
    const KCalendarCore::Todo::Ptr original = mTodos.at(index.row());
    KCalendarCore::Todo::Ptr changed(original->clone());
    switch (index.column()) {
    case TitleColumn: {
        const QString title = value.toString().simplified();
        if (title.isEmpty() || title == original->summary()) {
            return false;
        }
        changed->setSummary(title);
        break;
    }
    case StatusColumn: {
        const int status = value.toInt();
        if (status < NeedsAction || status > Cancelled || status == statusOf(original)) {
            return false;
        }
        setStatus(changed, static_cast<Status>(status));
        break;
    }
    case DueColumn:
    case StartColumn: {
        const QDate date = value.toDate();
        if (date == data(index, Qt::EditRole).toDate()) {
            return false;
        }
        setDate(changed, index.column() == DueColumn, date);
        break;
    }
    case PriorityColumn: {
        const int priority = value.toInt();
        if (priority < 0 || priority > 9 || priority == original->priority()) {
            return false;
        }
        changed->setPriority(priority);
        break;
    }
    case ProgressColumn: {
        const int percent = value.toInt();
        if (percent < 0 || percent > 100 || percent == original->percentComplete()) {
            return false;
        }
        if (percent == 100) {
            changed->setCompleted(QDateTime::currentDateTimeUtc());
        } else {
            if (changed->isCompleted()) {
                changed->setCompleted(false);
            }
            changed->setPercentComplete(percent);
        }
        break;
    }
    case TagsColumn: {
        QStringList tags;
        const QStringList parts = value.toString().split(u',');
        for (const QString &part : parts) {
            const QString tag = part.simplified();
            if (!tag.isEmpty() && !tags.contains(tag, Qt::CaseInsensitive)) {
                tags.append(tag);
            }
        }
        if (tags == original->categories()) {
            return false;
        }
        changed->setCategories(tags);
        break;
    }
    default:
        return false;
    }
    Q_EMIT todoEdited(original, changed);
    return true;
}

QString TaskTableModel::toCsv(const QAbstractItemModel *model, const QList<int> &columns)
{
    QStringList lines;
    QStringList header;
    for (const int column : columns) {
        header.append(csvField(model->headerData(column, Qt::Horizontal).toString()));
    }
    lines.append(header.join(u','));
    for (int row = 0, rows = model->rowCount(); row < rows; ++row) {
        QStringList fields;
        for (const int column : columns) {
            fields.append(csvField(model->index(row, column).data().toString()));
        }
        lines.append(fields.join(u','));
    }
    // CSV lines end with CRLF.
    return lines.join(u"\r\n"_s) + u"\r\n"_s;
}

void TaskTableModel::calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRebuildTimer.start();
}

void TaskTableModel::calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRebuildTimer.start();
}

void TaskTableModel::calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar)
{
    Q_UNUSED(incidence)
    Q_UNUSED(calendar)
    mRebuildTimer.start();
}
} // namespace KMail

#include "moc_tasktablemodel.cpp"
