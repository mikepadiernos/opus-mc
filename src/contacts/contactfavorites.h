/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QSet>
#include <QSortFilterProxyModel>

namespace KMail
{
/**
 * The favorite contacts (#569): marks them with a star in the first column
 * and, for the pinned Favorites view, lists only them. Rows are Akonadi
 * items; favorites are their item ids, kept on this computer.
 */
class ContactFavoritesModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit ContactFavoritesModel(QObject *parent = nullptr);
    ~ContactFavoritesModel() override;

    void setFavorites(const QSet<qint64> &favorites);
    [[nodiscard]] QSet<qint64> favorites() const;
    /** Lists only the favorites, or every row. */
    void setOnlyFavorites(bool only);
    [[nodiscard]] bool onlyFavorites() const;

    /** Counts the contacts and groups among @p source's top-level rows, or only the favorites among them. */
    [[nodiscard]] static int count(const QAbstractItemModel *source, const QSet<qint64> &favorites, bool onlyFavorites);

    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

protected:
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QSet<qint64> mFavorites;
    bool mOnlyFavorites = false;
};
} // namespace KMail
