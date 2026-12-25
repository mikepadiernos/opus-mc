/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <QList>
#include <QModelIndex>
#include <QString>
#include <QUrl>

class QAbstractItemModel;

namespace KMail::NewsSources
{
/**
 * Reads the News source contract (docs/development/news-sources.md) from the
 * feed tree: a model whose rows carry Akonadi collections under
 * EntityTreeModel::CollectionRole.
 *
 * Each top-level row is a source, such as Local Feeds or a Nextcloud News
 * account. Below it are folders and feeds; a feed is a collection with a
 * FeedAttribute. What may be changed comes from the collections' rights, so
 * the workspace needs no knowledge of a particular source.
 */

/** A place a feed can be subscribed in or moved to. */
struct Destination {
    Akonadi::Collection collection;
    /** Name shown to the user: the source, or "Source › Folder". */
    QString label;
};

[[nodiscard]] Akonadi::Collection collectionAt(const QModelIndex &index);
[[nodiscard]] bool isFeed(const Akonadi::Collection &collection);

/** Returns the source row that @p index belongs to, or an invalid index. */
[[nodiscard]] QModelIndex sourceOf(const QModelIndex &index);

/** Returns the row for collection @p id, or an invalid index. */
[[nodiscard]] QModelIndex indexOf(const QAbstractItemModel *model, Akonadi::Collection::Id id);

/** Returns every source's root collection, in tree order. */
[[nodiscard]] Akonadi::Collection::List sources(const QAbstractItemModel *model);

/** Returns the folders directly below @p source, in tree order. */
[[nodiscard]] Akonadi::Collection::List folders(const QModelIndex &source);

/** Whether a new folder or feed may be created in @p collection. */
[[nodiscard]] bool canCreateIn(const Akonadi::Collection &collection);
[[nodiscard]] bool canRename(const Akonadi::Collection &collection);
[[nodiscard]] bool canDelete(const Akonadi::Collection &collection);

/**
 * Returns where a feed can be subscribed: each source that accepts new
 * collections, then its folders that do, labelled with the source name when
 * there is more than one source.
 */
[[nodiscard]] QList<Destination> subscribeDestinations(const QAbstractItemModel *model);

/**
 * Returns where the feed at @p feed can be moved within its own source: the
 * top level and folders that accept collections, except where it already is.
 */
[[nodiscard]] QList<Destination> moveDestinations(const QModelIndex &feed);

/**
 * Returns where the feed at @p feed can be moved or copied in the other
 * sources: each top level and folder that accepts collections, labelled with
 * the source name. A source that already subscribes to the feed's address is
 * left out. The other source subscribes anew and downloads its own articles.
 */
[[nodiscard]] QList<Destination> transferDestinations(const QModelIndex &feed);

/** Whether the source at @p source has a feed with @p address. */
[[nodiscard]] bool hasFeed(const QModelIndex &source, const QUrl &address);

/** How a source's resource is doing, as shown beside its name. */
enum class SourceState {
    Online,
    /** Without a connection: changes are kept locally and sent later. */
    Offline,
    /** Signed out, misconfigured, or otherwise unable to sync until the user acts. */
    NeedsAttention,
};

/**
 * Returns the state of a source whose resource is @p online and reports
 * @p agentStatus (Akonadi::AgentInstance::Status: 0 idle, 1 running, 2 broken,
 * 3 not configured).
 */
[[nodiscard]] SourceState sourceState(bool online, int agentStatus);

/** Returns the sentence explaining @p state, or an empty string when online. */
[[nodiscard]] QString sourceStateText(SourceState state, const QString &statusMessage = {});
} // namespace KMail::NewsSources
