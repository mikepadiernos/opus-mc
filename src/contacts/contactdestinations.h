/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <QList>
#include <QString>

class QAbstractItemModel;

/**
 * Where a contact or group can be moved or copied (#22): the other address
 * books that take its kind of entry and accept new ones, from a model whose
 * rows carry Akonadi collections under EntityTreeModel::CollectionRole.
 */
namespace KMail::ContactDestinations
{
struct Destination {
    Akonadi::Collection collection;
    /** The address book's name, after its account's when it is nested, such as "Nextcloud › Family". */
    QString label;
};

/**
 * Returns the address books in @p addressBooks that take @p mimeType and new
 * entries, in tree order, leaving out @p current.
 */
[[nodiscard]] QList<Destination> forEntry(const QAbstractItemModel *addressBooks, Akonadi::Collection::Id current, const QString &mimeType);

/** Returns whether entries may be taken out of @p addressBook, as a move does. */
[[nodiscard]] bool canMoveOutOf(const Akonadi::Collection &addressBook);
}
