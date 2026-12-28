/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactfavorites.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/Item>

#include <QIcon>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
qint64 contactItemId(const QModelIndex &index)
{
    const auto item = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
    return item.isValid() ? item.id() : -1;
}
}

ContactFavoritesModel::ContactFavoritesModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

ContactFavoritesModel::~ContactFavoritesModel() = default;

void ContactFavoritesModel::setFavorites(const QSet<qint64> &favorites)
{
    if (mFavorites == favorites) {
        return;
    }
    mFavorites = favorites;
    invalidateFilter();
    // The stars change too.
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0, 0), index(rowCount() - 1, 0), {Qt::DecorationRole});
    }
}

QSet<qint64> ContactFavoritesModel::favorites() const
{
    return mFavorites;
}

void ContactFavoritesModel::setOnlyFavorites(bool only)
{
    if (mOnlyFavorites == only) {
        return;
    }
    mOnlyFavorites = only;
    invalidateFilter();
}

bool ContactFavoritesModel::onlyFavorites() const
{
    return mOnlyFavorites;
}

int ContactFavoritesModel::count(const QAbstractItemModel *source, const QSet<qint64> &favorites, bool onlyFavorites)
{
    if (!source) {
        return 0;
    }
    int found = 0;
    for (int row = 0, rows = source->rowCount(); row < rows; ++row) {
        const qint64 id = contactItemId(source->index(row, 0));
        if (id >= 0 && (!onlyFavorites || favorites.contains(id))) {
            ++found;
        }
    }
    return found;
}

QVariant ContactFavoritesModel::data(const QModelIndex &index, int role) const
{
    if (role == Qt::DecorationRole && index.column() == 0 && mFavorites.contains(contactItemId(mapToSource(index)))) {
        return QIcon::fromTheme(u"starred-symbolic"_s);
    }
    return QSortFilterProxyModel::data(index, role);
}

bool ContactFavoritesModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (!mOnlyFavorites) {
        return true;
    }
    return mFavorites.contains(contactItemId(sourceModel()->index(sourceRow, 0, sourceParent)));
}
} // namespace KMail

#include "moc_contactfavorites.cpp"
