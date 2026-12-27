/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "taskboard.h"

#include <QHash>
#include <QScrollArea>

#include <functional>

class QHBoxLayout;
class QListWidget;
class QListWidgetItem;

namespace KMail
{
/**
 * Shows the Tasks board (#516): a list of cards for each column, side by side.
 * A card moves by dragging it to another column, or with Move To in its
 * menu, which the Menu key opens too; Enter or a double-click opens it.
 */
class TaskBoardView : public QScrollArea
{
    Q_OBJECT
public:
    using Writable = std::function<bool(const KCalendarCore::Todo::Ptr &)>;

    explicit TaskBoardView(QWidget *parent = nullptr);
    ~TaskBoardView() override;

    /** Shows @p columns, keeping the chosen task chosen; only tasks @p writable accepts can be moved. */
    void setColumns(const QList<TaskBoard::Column> &columns, const Writable &writable);
    [[nodiscard]] KCalendarCore::Todo::Ptr currentTodo() const;

Q_SIGNALS:
    void currentTodoChanged(const KCalendarCore::Todo::Ptr &todo);
    void todoActivated(const KCalendarCore::Todo::Ptr &todo);
    /** @p todo was moved from the column @p from to the column @p to. */
    void moveRequested(const KCalendarCore::Todo::Ptr &todo, const QString &from, const QString &to);

private:
    class ColumnList;
    void choose(QListWidget *list, QListWidgetItem *item);
    void showMenu(ColumnList *list, const QPoint &position);
    [[nodiscard]] KCalendarCore::Todo::Ptr todoOf(const QListWidgetItem *item) const;

    QWidget *const mBoard;
    QHBoxLayout *const mLayout;
    QList<ColumnList *> mLists;
    QHash<QString, KCalendarCore::Todo::Ptr> mTodos;
    QList<TaskBoard::Column> mColumns;
    QListWidget *mCurrentList = nullptr;
};
} // namespace KMail
