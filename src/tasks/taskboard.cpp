/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "taskboard.h"
#include "tasktablemodel.h"

#include <KLocalizedString>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail::TaskBoard
{
namespace
{
struct Choice {
    QString key;
    QString title;
};

QList<Choice> statusChoices()
{
    return {
        {u"needsaction"_s, i18nc("@title:column task status", "Needs Action")},
        {u"inprogress"_s, i18nc("@title:column task status", "In Progress")},
        {u"completed"_s, i18nc("@title:column task status", "Completed")},
        {u"cancelled"_s, i18nc("@title:column task status", "Cancelled")},
    };
}

QList<Choice> priorityChoices()
{
    return {
        {u"high"_s, i18nc("@title:column task priority", "High")},
        {u"medium"_s, i18nc("@title:column task priority", "Medium")},
        {u"low"_s, i18nc("@title:column task priority", "Low")},
        {u"none"_s, i18nc("@title:column task priority", "No Priority")},
    };
}

/** The status column's position, as TaskTableModel::Status. */
int statusIndex(const KCalendarCore::Todo::Ptr &todo)
{
    return TaskTableModel::statusOf(todo);
}

/** The priority column's position: high (1 to 4), medium (5), low (6 to 9), none. */
int priorityIndex(int priority)
{
    if (priority == 0) {
        return 3;
    }
    return priority < 5 ? 0 : (priority == 5 ? 1 : 2);
}

int keyIndex(const QList<Choice> &choices, const QString &key)
{
    for (int i = 0; i < choices.size(); ++i) {
        if (choices.at(i).key == key) {
            return i;
        }
    }
    return -1;
}

bool before(const KCalendarCore::Todo::Ptr &left, const KCalendarCore::Todo::Ptr &right)
{
    if (left->hasDueDate() != right->hasDueDate()) {
        return left->hasDueDate();
    }
    if (left->hasDueDate() && left->dtDue() != right->dtDue()) {
        return left->dtDue() < right->dtDue();
    }
    const int leftPriority = left->priority() == 0 ? 10 : left->priority();
    const int rightPriority = right->priority() == 0 ? 10 : right->priority();
    if (leftPriority != rightPriority) {
        return leftPriority < rightPriority;
    }
    return left->summary().toLower().localeAwareCompare(right->summary().toLower()) < 0;
}

QStringList tagsOf(const KCalendarCore::Todo::Ptr &todo)
{
    QStringList tags;
    const QStringList categories = todo->categories();
    for (const QString &category : categories) {
        const QString tag = category.trimmed();
        if (!tag.isEmpty() && !tags.contains(tag, Qt::CaseInsensitive)) {
            tags.append(tag);
        }
    }
    return tags;
}
}

QList<Column> columns(const KCalendarCore::Todo::List &todos, Grouping grouping)
{
    QList<Column> result;
    if (grouping == Grouping::Tag) {
        Column untagged{QString(), i18nc("@title:column tasks without a tag", "No Tag"), {}};
        for (const KCalendarCore::Todo::Ptr &todo : todos) {
            const QStringList tags = tagsOf(todo);
            if (tags.isEmpty()) {
                untagged.todos.append(todo);
            }
            for (const QString &tag : tags) {
                auto column = std::find_if(result.begin(), result.end(), [&tag](const Column &candidate) {
                    return candidate.key.compare(tag, Qt::CaseInsensitive) == 0;
                });
                if (column == result.end()) {
                    result.append(Column{tag, tag, {}});
                    column = result.end() - 1;
                }
                column->todos.append(todo);
            }
        }
        std::sort(result.begin(), result.end(), [](const Column &left, const Column &right) {
            return left.title.toLower().localeAwareCompare(right.title.toLower()) < 0;
        });
        result.append(untagged);
    } else {
        const QList<Choice> choices = grouping == Grouping::Status ? statusChoices() : priorityChoices();
        for (const Choice &choice : choices) {
            result.append(Column{choice.key, choice.title, {}});
        }
        for (const KCalendarCore::Todo::Ptr &todo : todos) {
            const int index = grouping == Grouping::Status ? statusIndex(todo) : priorityIndex(todo->priority());
            result[index].todos.append(todo);
        }
    }
    for (Column &column : result) {
        std::stable_sort(column.todos.begin(), column.todos.end(), before);
    }
    return result;
}

KCalendarCore::Todo::Ptr moved(const KCalendarCore::Todo::Ptr &todo, Grouping grouping, const QString &from, const QString &to)
{
    if (!todo) {
        return {};
    }
    switch (grouping) {
    case Grouping::Status: {
        const int status = keyIndex(statusChoices(), to);
        if (status < 0 || status == statusIndex(todo)) {
            return {};
        }
        KCalendarCore::Todo::Ptr changed(todo->clone());
        TaskTableModel::setStatus(changed, static_cast<TaskTableModel::Status>(status));
        return changed;
    }
    case Grouping::Priority: {
        const int index = keyIndex(priorityChoices(), to);
        if (index < 0 || index == priorityIndex(todo->priority())) {
            return {};
        }
        KCalendarCore::Todo::Ptr changed(todo->clone());
        changed->setPriority(QList<int>{1, 5, 9, 0}.at(index));
        return changed;
    }
    case Grouping::Tag: {
        if (from.compare(to, Qt::CaseInsensitive) == 0) {
            return {};
        }
        QStringList tags = tagsOf(todo);
        if (!from.isEmpty()) {
            tags.removeIf([&from](const QString &tag) {
                return tag.compare(from, Qt::CaseInsensitive) == 0;
            });
        }
        if (to.isEmpty()) {
            // To "No Tag": the task keeps no tag at all.
            tags.clear();
        } else if (!tags.contains(to, Qt::CaseInsensitive)) {
            tags.append(to);
        }
        if (tags == todo->categories()) {
            return {};
        }
        KCalendarCore::Todo::Ptr changed(todo->clone());
        changed->setCategories(tags);
        return changed;
    }
    }
    return {};
}

QString groupingName(Grouping grouping)
{
    switch (grouping) {
    case Grouping::Priority:
        return u"priority"_s;
    case Grouping::Tag:
        return u"tag"_s;
    case Grouping::Status:
        break;
    }
    return u"status"_s;
}

Grouping groupingNamed(const QString &name)
{
    if (name == "priority"_L1) {
        return Grouping::Priority;
    }
    if (name == "tag"_L1) {
        return Grouping::Tag;
    }
    return Grouping::Status;
}
}
