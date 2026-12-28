/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/ETMCalendar>

#include <KCalendarCore/Todo>

#include <QWidget>

class KMessageWidget;
class QAction;
class QComboBox;
class QLineEdit;
class QModelIndex;
class QPushButton;
class QSortFilterProxyModel;
class QStackedWidget;
class QTableView;
class QToolButton;
class QTextBrowser;
class QTreeView;

namespace Akonadi
{
class IncidenceChanger;
}

namespace KMail
{
class CalendarSources;
class FolderAccordion;
class PinnedViews;
class TaskBoardView;
class TaskModel;
class TaskTableModel;

/**
 * The Tasks area of the main window (roadmap M06 item 2, #303).
 *
 * Task lists from every source are listed with a checkbox that shows or hides
 * them. Tasks are grouped by when they are due; a task's check box completes
 * or reopens it, the entry line adds one, and Edit and Delete act on the
 * chosen one. Every change goes through Akonadi, so it applies at once offline
 * and reaches the server when the account is online again.
 */
class TasksWorkspace final : public QWidget
{
    Q_OBJECT
public:
    explicit TasksWorkspace(QWidget *parent = nullptr);
    ~TasksWorkspace() override;

    /** Moves keyboard focus to the task list column, the workspace's primary column. */
    void focusPrimaryColumn();

    /** Returns the details of @p todo as HTML, with the name of its list. */
    [[nodiscard]] static QString detailsHtml(const KCalendarCore::Todo::Ptr &todo, const QString &listName);

private:
    /** The list new tasks go to: the chosen one when it takes tasks, else the first that does. */
    [[nodiscard]] Akonadi::Collection targetList() const;
    [[nodiscard]] KCalendarCore::Todo::Ptr currentTodo() const;
    void addTask();
    void setCompleted(const KCalendarCore::Todo::Ptr &todo, bool completed);
    void editCurrent();
    void deleteCurrent();
    void showTask(const QModelIndex &index);
    void updateEntry();
    /** Lists the tasks' tags to filter by, keeping the chosen one while a task has it (#459). */
    void updateTagFilter();
    enum class View {
        List,
        Table,
        Board,
    };
    /** Shows the list, the table (#128), or the board (#516), and keeps the choice. */
    void showView(View view);
    /** Fills the board from the table's tasks, by the chosen grouping. */
    void fillBoard();
    /** Moves @p todo on the board from the column @p from to @p to, with Undo (#516). */
    void moveOnBoard(const KCalendarCore::Todo::Ptr &todo, const QString &from, const QString &to);
    /** Whether @p todo's list lets it be changed. */
    [[nodiscard]] bool writable(const KCalendarCore::Todo::Ptr &todo) const;
    void showTodo(const KCalendarCore::Todo::Ptr &todo);
    /** Offers to show or hide each of the table's columns. */
    void showTableHeaderMenu(const QPoint &position);
    void saveTableLayout();
    /** Saves a task changed in the table (#514). */
    void saveEdit(const KCalendarCore::Todo::Ptr &original, const KCalendarCore::Todo::Ptr &changed);
    /** Keeps the table's chosen rows and cell while it is built again, and chooses them again after. */
    void keepTableSelection();
    void restoreTableSelection();
    /** Saves the table's rows, as sorted, with its shown columns in their order, as CSV. */
    void exportCsv();
    void showError(const QString &message);
    /** Shows @p message with Undo for the last change. */
    void showUndo(const QString &message);

    const Akonadi::ETMCalendar::Ptr mCalendar;
    Akonadi::IncidenceChanger *const mChanger;
    CalendarSources *mSources = nullptr;
    TaskModel *mTasks = nullptr;
    QTreeView *const mListView;
    /** The task lists in their column, with the accordion's headers (#556). */
    QWidget *mListColumn = nullptr;
    FolderAccordion *mAccordion = nullptr;
    /** All Tasks, Today, Overdue, and Scheduled above the task lists (#564). */
    PinnedViews *mPinned = nullptr;
    QLineEdit *const mEntry;
    QComboBox *mTagFilter = nullptr;
    QTreeView *const mTaskView;
    TaskTableModel *mTable = nullptr;
    QSortFilterProxyModel *mTableSort = nullptr;
    QTableView *mTableView = nullptr;
    QStringList mKeptRows;
    QString mKeptCurrent;
    int mKeptColumn = 0;
    QStackedWidget *mTaskViews = nullptr;
    QToolButton *mListButton = nullptr;
    QToolButton *mTableButton = nullptr;
    QToolButton *mBoardButton = nullptr;
    TaskBoardView *mBoard = nullptr;
    QComboBox *mBoardGrouping = nullptr;
    QAction *mUndoAction = nullptr;
    QTextBrowser *const mDetails;
    QPushButton *const mEditButton;
    QPushButton *const mDeleteButton;
    KMessageWidget *const mMessage;
};
} // namespace KMail
