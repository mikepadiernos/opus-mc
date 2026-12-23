/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <QHash>
#include <QList>
#include <QModelIndex>
#include <QString>

class QAbstractItemModel;

/**
 * Folder roles from the design (docs/philosophy/design.md, "Folder roles and
 * navigation"): which folder of an account is its Inbox, Drafts, Sent, Archive,
 * Junk, or Trash. Roles come from the account's configured folders and from the
 * folders' special-collection attributes, never from folder names alone.
 */
namespace KMail::FolderRoles
{
enum class Role {
    Inbox,
    Drafts,
    Sent,
    Archive,
    Junk,
    Trash,
};

/** Every role, in the order the design lists them. */
[[nodiscard]] QList<Role> allRoles();

/** Returns the role's name, as its Go menu entry shows it. */
[[nodiscard]] QString name(Role role);

/** Returns the role's symbolic theme icon name. */
[[nodiscard]] QString iconName(Role role);

/** Returns the special-collection type Akonadi uses for @p role, or an empty one when there is none. */
[[nodiscard]] QByteArray specialCollectionType(Role role);

/**
 * Returns the top-level folder of the account @p index belongs to, in a model
 * whose rows carry Akonadi collections under EntityTreeModel::CollectionRole.
 */
[[nodiscard]] QModelIndex accountRoot(const QModelIndex &index);

/**
 * Returns the folder with @p role for the account at @p root: the folder in
 * @p configured for the role when there is one, otherwise the folder of the
 * account marked with the role's special-collection type. Returns an invalid
 * collection when the account has none.
 */
[[nodiscard]] Akonadi::Collection
find(const QAbstractItemModel *model, const QModelIndex &root, Role role, const QHash<Role, Akonadi::Collection::Id> &configured = {});
}
