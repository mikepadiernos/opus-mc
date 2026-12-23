/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "sourcelabelmodel.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>

#include <KLocalizedString>

#include <utility>

namespace KMail
{
SourceLabelModel::SourceLabelModel(const QString &mimeType, AccountName accountName, QObject *parent)
    : QIdentityProxyModel(parent)
    , mMimeType(mimeType)
    , mAccountName(std::move(accountName))
{
}

SourceLabelModel::~SourceLabelModel() = default;

QVariant SourceLabelModel::data(const QModelIndex &index, int role) const
{
    if (role != Qt::DisplayRole && role != Qt::ToolTipRole) {
        return QIdentityProxyModel::data(index, role);
    }
    const auto collection = QIdentityProxyModel::data(index, Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    // Only the calendars or lists themselves; an account's own row keeps its name.
    if (!collection.isValid() || !collection.contentMimeTypes().contains(mMimeType)) {
        return QIdentityProxyModel::data(index, role);
    }
    const bool writable = (collection.rights() & Akonadi::Collection::CanCreateItem) && (collection.rights() & Akonadi::Collection::CanChangeItem);
    const QString name = QIdentityProxyModel::data(index, Qt::DisplayRole).toString();
    if (role == Qt::DisplayRole) {
        return writable ? name : i18nc("@item a calendar or task list that cannot be changed", "%1 (read-only)", name);
    }
    QStringList lines{name};
    if (const QString account = mAccountName ? mAccountName(collection.resource()) : QString(); !account.isEmpty()) {
        lines.append(i18nc("@info:tooltip %1 is an account name", "Account: %1", account));
    }
    lines.append(writable ? i18nc("@info:tooltip", "Entries can be added and changed here.")
                          : i18nc("@info:tooltip", "Read-only: entries can be seen here but not added or changed."));
    return lines.join(u'\n');
}
} // namespace KMail

#include "moc_sourcelabelmodel.cpp"
