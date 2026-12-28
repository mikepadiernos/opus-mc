/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QString>

class QAction;
class QModelIndex;
class QObject;
class QTreeView;
class QWidget;

namespace KMail
{
class FolderAccordion;

/**
 * Mail's accordion for the other features' first columns (#556): Calendar's
 * calendars, Tasks' lists, Contacts' address books, Notes' folders, and
 * News' feeds. Each account is a section with its header, one open at a time,
 * with the same keys as Mail: Up and Down move through the open section's
 * entries and on to the next header, Left on an entry at the top goes to its
 * header, Enter or Space on a header opens or closes it, and the Menu key on
 * a header offers its actions. A setting per feature turns it off for the
 * plain tree.
 */
namespace FeatureAccordion
{
/** What a feature's first column lists, for its words. */
enum class Kind {
    Calendars,
    TaskLists,
    AddressBooks,
    NoteFolders,
    Feeds,
};

/**
 * Puts @p view in a column of its own, with a box layout the accordion can
 * add its headers to, and returns the column; the view keeps its model and
 * selection model.
 */
[[nodiscard]] QWidget *column(QTreeView *view, QWidget *parent);

/**
 * Presents @p view, which must be in a column from column(), as an accordion
 * for @p kind, saved in the settings group @p group.
 */
[[nodiscard]] FolderAccordion *install(QTreeView *view, Kind kind, const QString &group);

/** A checkable action that turns the accordion on and off, as View > Accordion Folder List does in Mail. */
[[nodiscard]] QAction *toggleAction(FolderAccordion *accordion, Kind kind, QObject *parent);

/**
 * A section header's counts for @p kind: how many calendars, task lists,
 * address books, or folders the section holds, and how many of them are
 * hidden; for a section that is itself one, whether it is hidden. Empty when
 * there is nothing to say.
 */
[[nodiscard]] QString countsText(const QModelIndex &section, Kind kind);
}
} // namespace KMail
