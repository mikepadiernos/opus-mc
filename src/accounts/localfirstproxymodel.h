/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QSortFilterProxyModel>
#include <QString>

namespace KMail
{
/**
 * Lists a feature's local source first among its sources (#456), as Local
 * Folders and Local Feeds are: the top-level rows whose collection belongs
 * to the local resource come first. Every other row keeps the order of the
 * source model, so only the local source moves.
 *
 * The source model's rows carry Akonadi collections under
 * EntityTreeModel::CollectionRole.
 */
class LocalFirstProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    explicit LocalFirstProxyModel(QObject *parent = nullptr);

    /** Sets the identifier of the local source's resource; empty keeps the source order. */
    void setLocalResource(const QString &identifier);
    [[nodiscard]] QString localResource() const;

protected:
    [[nodiscard]] bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    [[nodiscard]] bool isLocal(const QModelIndex &index) const;

    QString mLocalResource;
};
} // namespace KMail
