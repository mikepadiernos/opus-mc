/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "folderroles.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/SpecialCollectionAttribute>

#include <KLocalizedString>

#include <QAbstractItemModel>

using namespace Qt::Literals::StringLiterals;

namespace KMail::FolderRoles
{
namespace
{
Akonadi::Collection collectionAt(const QModelIndex &index)
{
    return index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
}

/** Searches the subtree below @p parent, depth first, for a collection that @p matches. */
template<typename Predicate>
Akonadi::Collection search(const QAbstractItemModel *model, const QModelIndex &parent, Predicate matches)
{
    for (int row = 0; row < model->rowCount(parent); ++row) {
        const QModelIndex child = model->index(row, 0, parent);
        const Akonadi::Collection collection = collectionAt(child);
        if (collection.isValid() && matches(collection)) {
            return collection;
        }
        if (const Akonadi::Collection found = search(model, child, matches); found.isValid()) {
            return found;
        }
    }
    return {};
}
} // namespace

QList<Role> allRoles()
{
    return {Role::Inbox, Role::Drafts, Role::Sent, Role::Archive, Role::Junk, Role::Trash};
}

QString name(Role role)
{
    switch (role) {
    case Role::Inbox:
        return i18nc("@action:inmenu folder role", "Inbox");
    case Role::Drafts:
        return i18nc("@action:inmenu folder role", "Drafts");
    case Role::Sent:
        return i18nc("@action:inmenu folder role", "Sent");
    case Role::Archive:
        return i18nc("@action:inmenu folder role", "Archive");
    case Role::Junk:
        return i18nc("@action:inmenu folder role", "Junk");
    case Role::Trash:
        return i18nc("@action:inmenu folder role", "Trash");
    }
    return {};
}

QString iconName(Role role)
{
    switch (role) {
    case Role::Inbox:
        return u"mail-folder-inbox-symbolic"_s;
    case Role::Drafts:
        return u"document-edit-symbolic"_s;
    case Role::Sent:
        return u"mail-folder-sent-symbolic"_s;
    case Role::Archive:
        return u"folder-tar-symbolic"_s;
    case Role::Junk:
        return u"mail-mark-junk-symbolic"_s;
    case Role::Trash:
        return u"user-trash-symbolic"_s;
    }
    return {};
}

QByteArray specialCollectionType(Role role)
{
    switch (role) {
    case Role::Inbox:
        return "inbox";
    case Role::Drafts:
        return "drafts";
    case Role::Sent:
        return "sent-mail";
    case Role::Junk:
        return "spam";
    case Role::Trash:
        return "trash";
    case Role::Archive:
        break;
    }
    return {};
}

QModelIndex accountRoot(const QModelIndex &index)
{
    QModelIndex root = index;
    while (root.isValid() && root.parent().isValid()) {
        root = root.parent();
    }
    return root;
}

Akonadi::Collection find(const QAbstractItemModel *model, const QModelIndex &root, Role role, const QHash<Role, Akonadi::Collection::Id> &configured)
{
    if (!model || !root.isValid()) {
        return {};
    }
    // The account's own settings come first, wherever they point.
    if (const Akonadi::Collection::Id id = configured.value(role, -1); id >= 0) {
        const Akonadi::Collection found = search(model, QModelIndex(), [id](const Akonadi::Collection &collection) {
            return collection.id() == id;
        });
        if (found.isValid()) {
            return found;
        }
    }
    const QByteArray type = specialCollectionType(role);
    if (type.isEmpty()) {
        return {};
    }
    const Akonadi::Collection account = collectionAt(root);
    if (const auto *attribute = account.attribute<Akonadi::SpecialCollectionAttribute>(); attribute && attribute->collectionType() == type) {
        return account;
    }
    return search(model, root, [&type](const Akonadi::Collection &collection) {
        const auto *attribute = collection.attribute<Akonadi::SpecialCollectionAttribute>();
        return attribute && attribute->collectionType() == type;
    });
}
}
