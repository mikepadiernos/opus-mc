/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QWidget>

class QAbstractItemModel;
class QHBoxLayout;
class QLabel;
class QListView;
class QScrollArea;
class QTreeView;

namespace KMail
{
/**
 * Nested folder columns (roadmap M00 item 7, docs/development/layout.md
 * "Nested mail folders"): the subfolders of the folder chosen in the folder
 * list open in a column to its right, theirs in the next, to any depth.
 *
 * While they are on, the folder list is flat: it lists the accounts and their
 * folders, and a folder's subfolders open in the columns instead of under it.
 * Folders it had open are closed, and open again when the columns are off.
 *
 * The columns only present the folder list's own model, with each column's
 * root at the folder before it, and choose folders through the folder list's
 * selection, so the current folder, its messages, and every folder action
 * stay the folder list's. Whatever chooses a folder, the columns open along
 * its path; choosing a higher folder in the columns replaces the columns after
 * it. Each column keeps its choice and scroll position, the path shows above
 * them, and they scroll sideways when there is no room.
 */
class FolderColumns : public QWidget
{
    Q_OBJECT
public:
    /** Presents the folders of @p tree, the folder list. */
    explicit FolderColumns(QTreeView *tree, QWidget *parent = nullptr);
    ~FolderColumns() override;

    /** Turns the columns on or off; off, they are hidden and take no keys. */
    void setOn(bool on);
    [[nodiscard]] bool isOn() const;

    /** How many columns are open. */
    [[nodiscard]] int levels() const;
    /** The column at @p level, from 0, or nullptr. */
    [[nodiscard]] QListView *column(int level) const;
    /** The full path of the folder chosen last, such as "Work › Projects › Client A". */
    [[nodiscard]] QString path() const;

    /** Moves from the folder list into the first column, choosing its folder; returns whether there is one. */
    bool enter();
    /** Focuses the column of the folder chosen last, such as when coming back from the messages, without choosing again. */
    void focusChosen();
    /**
     * Moves from the column holding @p target to the next one (@p forward)
     * or the previous one, choosing that column's folder. Returns false at
     * the ends: before the first column the folder list takes over, and after
     * the last one the messages.
     */
    bool step(QWidget *target, bool forward);

Q_SIGNALS:
    /** The columns opened or closed. */
    void levelsChanged(int levels);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    /** Opens the columns along the path of the folder list's current folder. */
    void restart();
    /** Whether the folder list may show @p index's subfolders: only an account's, while the columns are on. */
    [[nodiscard]] bool listsSubfolders(const QModelIndex &index) const;
    /** Closes the folders the flat folder list must not show open, remembering them. */
    void flattenTree();
    /** Opens the folders closed for the columns again. */
    void restoreTree();
    /** Keeps the first @p kept columns and opens the next for @p parent when it has subfolders. */
    void openAfter(int kept, const QModelIndex &parent);
    /** Chooses the folder at @p index through the folder list, without starting the columns again. */
    void choose(const QModelIndex &index);
    void columnChanged(int level, const QModelIndex &current);
    /** Closes columns whose folder is gone. */
    void prune();
    void updatePath();
    void updateVisibility();

    QPointer<QTreeView> mTree;
    QLabel *const mPath;
    QScrollArea *const mScroll;
    QWidget *const mStrip;
    QHBoxLayout *const mStripLayout;
    QList<QListView *> mColumns;
    /** The folder each column lists the subfolders of. */
    QList<QPersistentModelIndex> mRoots;
    QPersistentModelIndex mChosen;
    /** Folders closed while the columns are on, to open again after. */
    QList<QPersistentModelIndex> mClosed;
    bool mOn = false;
    bool mChoosing = false;
    bool mRestoring = false;
};
} // namespace KMail
