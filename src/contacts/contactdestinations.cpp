/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactdestinations.h"

#include <Akonadi/EntityTreeModel>

#include <KLocalizedString>

#include <QAbstractItemModel>

namespace KMail::ContactDestinations
{
namespace
{
void collect(const QAbstractItemModel *model,
             const QModelIndex &parent,
             const QString &parentLabel,
             Akonadi::Collection::Id current,
             const QString &mimeType,
             QList<Destination> &result)
{
    for (int row = 0, rows = model->rowCount(parent); row < rows; ++row) {
        const QModelIndex index = model->index(row, 0, parent);
        const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
        if (!collection.isValid()) {
            continue;
        }
        const QString name = collection.displayName();
        const QString label = parentLabel.isEmpty() ? name : i18nc("@item account and address book", "%1 › %2", parentLabel, name);
        if (collection.id() != current && collection.contentMimeTypes().contains(mimeType)
            && collection.rights().testFlag(Akonadi::Collection::CanCreateItem)) {
            result.append({collection, label});
        }
        collect(model, index, label, current, mimeType, result);
    }
}
}

QList<Destination> forEntry(const QAbstractItemModel *addressBooks, Akonadi::Collection::Id current, const QString &mimeType)
{
    QList<Destination> result;
    if (addressBooks && !mimeType.isEmpty()) {
        collect(addressBooks, {}, QString(), current, mimeType, result);
    }
    return result;
}

bool canMoveOutOf(const Akonadi::Collection &addressBook)
{
    return addressBook.rights().testFlag(Akonadi::Collection::CanDeleteItem);
}
}
