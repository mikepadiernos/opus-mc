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
