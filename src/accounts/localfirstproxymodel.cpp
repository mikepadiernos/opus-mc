/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "localfirstproxymodel.h"

#include <Akonadi/EntityTreeModel>

namespace KMail
{
LocalFirstProxyModel::LocalFirstProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // Rows that arrive later are placed too.
    setDynamicSortFilter(true);
    sort(0, Qt::AscendingOrder);
}

void LocalFirstProxyModel::setLocalResource(const QString &identifier)
{
    if (identifier == mLocalResource) {
        return;
    }
    mLocalResource = identifier;
    invalidate();
}

QString LocalFirstProxyModel::localResource() const
{
    return mLocalResource;
}

bool LocalFirstProxyModel::isLocal(const QModelIndex &index) const
{
    return !mLocalResource.isEmpty() && index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>().resource() == mLocalResource;
}

bool LocalFirstProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    if (!left.parent().isValid()) {
        const bool leftLocal = isLocal(left);
        if (leftLocal != isLocal(right)) {
            return leftLocal;
        }
    }
    // Otherwise the source model's order.
    return left.row() < right.row();
}
} // namespace KMail
