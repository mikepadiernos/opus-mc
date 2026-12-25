/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "newssources.h"

#include "feedattribute.h"

#include <Akonadi/EntityTreeModel>

#include <KLocalizedString>

#include <QAbstractItemModel>

namespace KMail::NewsSources
{
Akonadi::Collection collectionAt(const QModelIndex &index)
{
    return index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
}

bool isFeed(const Akonadi::Collection &collection)
{
    return collection.hasAttribute<OpusMC::Feeds::FeedAttribute>();
}

QModelIndex sourceOf(const QModelIndex &index)
{
    QModelIndex current = index;
    while (current.isValid() && current.parent().isValid()) {
        current = current.parent();
    }
    return current;
}

QModelIndex indexOf(const QAbstractItemModel *model, Akonadi::Collection::Id id)
{
    QList<QModelIndex> pending{QModelIndex()};
    while (!pending.isEmpty()) {
        const QModelIndex parent = pending.takeFirst();
        for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            if (collectionAt(index).id() == id) {
                return index;
            }
            pending.append(index);
        }
    }
    return {};
}

Akonadi::Collection::List sources(const QAbstractItemModel *model)
{
    Akonadi::Collection::List result;
    for (int row = 0, count = model->rowCount(); row < count; ++row) {
        result.append(collectionAt(model->index(row, 0)));
    }
    return result;
}

Akonadi::Collection::List folders(const QModelIndex &source)
{
    Akonadi::Collection::List result;
    const QAbstractItemModel *model = source.model();
    if (!model) {
        return result;
    }
    for (int row = 0, count = model->rowCount(source); row < count; ++row) {
        const Akonadi::Collection collection = collectionAt(model->index(row, 0, source));
        if (!isFeed(collection)) {
            result.append(collection);
        }
    }
    return result;
}

bool canCreateIn(const Akonadi::Collection &collection)
{
    return !isFeed(collection) && collection.rights().testFlag(Akonadi::Collection::CanCreateCollection);
}

bool canRename(const Akonadi::Collection &collection)
{
    return collection.rights().testFlag(Akonadi::Collection::CanChangeCollection);
}

bool canDelete(const Akonadi::Collection &collection)
{
    return collection.rights().testFlag(Akonadi::Collection::CanDeleteCollection);
}

QList<Destination> subscribeDestinations(const QAbstractItemModel *model)
{
    QList<Destination> result;
    const int sourceCount = model->rowCount();
    for (int row = 0; row < sourceCount; ++row) {
        const QModelIndex source = model->index(row, 0);
        const Akonadi::Collection root = collectionAt(source);
        const QString sourceName = root.displayName();
        if (canCreateIn(root)) {
            result.append({root, sourceName});
        }
        const Akonadi::Collection::List sourceFolders = folders(source);
        for (const Akonadi::Collection &folder : sourceFolders) {
            if (canCreateIn(folder)) {
                const QString label = sourceCount > 1 ? i18nc("@item source and folder", "%1 › %2", sourceName, folder.displayName()) : folder.displayName();
                result.append({folder, label});
            }
        }
    }
    return result;
}

QList<Destination> moveDestinations(const QModelIndex &feed)
{
    QList<Destination> result;
    if (!isFeed(collectionAt(feed))) {
        return result;
    }
    const Akonadi::Collection::Id current = collectionAt(feed.parent()).id();
    const QModelIndex source = sourceOf(feed);
    const Akonadi::Collection root = collectionAt(source);
    if (canCreateIn(root) && root.id() != current) {
        result.append({root, i18nc("@item no folder", "Top Level")});
    }
    const Akonadi::Collection::List sourceFolders = folders(source);
    for (const Akonadi::Collection &folder : sourceFolders) {
        if (canCreateIn(folder) && folder.id() != current) {
            result.append({folder, folder.displayName()});
        }
    }
    return result;
}

bool hasFeed(const QModelIndex &source, const QUrl &address)
{
    const QAbstractItemModel *model = source.model();
    if (!model) {
        return false;
    }
    QList<QModelIndex> pending{source};
    while (!pending.isEmpty()) {
        const QModelIndex parent = pending.takeFirst();
        for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            const Akonadi::Collection collection = collectionAt(index);
            const auto *feed = collection.attribute<OpusMC::Feeds::FeedAttribute>();
            if (feed && feed->address() == address) {
                return true;
            }
            pending.append(index);
        }
    }
    return false;
}

QList<Destination> transferDestinations(const QModelIndex &feed)
{
    QList<Destination> result;
    const Akonadi::Collection collection = collectionAt(feed);
    const auto *attribute = collection.attribute<OpusMC::Feeds::FeedAttribute>();
    if (!attribute) {
        return result;
    }
    const QAbstractItemModel *model = feed.model();
    const QModelIndex own = sourceOf(feed);
    for (int row = 0, count = model->rowCount(); row < count; ++row) {
        const QModelIndex source = model->index(row, 0);
        if (source == own || hasFeed(source, attribute->address())) {
            continue;
        }
        const Akonadi::Collection root = collectionAt(source);
        const QString sourceName = root.displayName();
        if (canCreateIn(root)) {
            result.append({root, sourceName});
        }
        const Akonadi::Collection::List sourceFolders = folders(source);
        for (const Akonadi::Collection &folder : sourceFolders) {
            if (canCreateIn(folder)) {
                result.append({folder, i18nc("@item source and folder", "%1 › %2", sourceName, folder.displayName())});
            }
        }
    }
    return result;
}

SourceState sourceState(bool online, int agentStatus)
{
    // Broken (2) and NotConfigured (3) need the user, whether online or not.
    if (agentStatus == 2 || agentStatus == 3) {
        return SourceState::NeedsAttention;
    }
    return online ? SourceState::Online : SourceState::Offline;
}

QString sourceStateText(SourceState state, const QString &statusMessage)
{
    switch (state) {
    case SourceState::Online:
        return {};
    case SourceState::Offline:
        return i18nc("@info:tooltip", "Offline. Articles stay readable, and changes are kept and sent when the connection returns.");
    case SourceState::NeedsAttention:
        return statusMessage.isEmpty() ? i18nc("@info:tooltip", "This source needs attention before it can sync. Changes are kept meanwhile.")
                                       : i18nc("@info:tooltip %1 is the reason", "%1 Changes are kept meanwhile.", statusMessage);
    }
    return {};
}
} // namespace KMail::NewsSources
