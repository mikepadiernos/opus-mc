/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedfetcher.h"
#include "feedparser.h"
#include "feedstore.h"

#include <Akonadi/ResourceBase>

#include <functional>
#include <memory>

class QTimer;

namespace OpusMC::Feeds
{
/**
 * Akonadi resource for local RSS and Atom feeds.
 *
 * Collections: a "Local Feeds" root, folders below it, and feeds below the
 * root or a folder. A client subscribes by creating a collection with a
 * FeedAttribute holding the address, and adds a folder by creating a
 * collection without one. Articles are items of the feed collections; read
 * and starred are the seen and flagged flags, kept only in Akonadi.
 *
 * A feed subscribed under its own address as the name, as the News workspace
 * does, takes the feed's title on its first successful update, made unique
 * among the feeds and folders beside it. A name the client chose is kept.
 *
 * After each successful update, read and unstarred articles beyond the newest
 * KeepReadArticles (General group, default 200, 0 keeps all) that the feed no
 * longer lists are deleted; see articlesToPurge().
 *
 * The feed and folder list, with each feed's update status, is kept in a JSON
 * file in the profile's data directory. Feeds update on request and every
 * UpdateIntervalMinutes (General group of the resource configuration,
 * default 60).
 *
 * Akonadi applies a client's change before the resource sees it, so a change
 * the resource cannot accept, such as a subscription to a non-web address or
 * a folder inside a folder, is undone here and reported with warning().
 */
class FeedResource : public Akonadi::ResourceBase, public Akonadi::AgentBase::ObserverV2
{
    Q_OBJECT
public:
    explicit FeedResource(const QString &id);
    ~FeedResource() override;

    /** Remote id of the root collection. */
    static constexpr QLatin1StringView rootRemoteId{"opus-mc-local-feeds"};
    /** Prefix of folder remote ids; the folder name follows. */
    static constexpr QLatin1StringView folderPrefix{"folder:"};
    static constexpr int defaultUpdateIntervalMinutes = 60;

protected:
    void retrieveCollections() override;
    void retrieveItems(const Akonadi::Collection &collection) override;
    bool retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts) override;

    void itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection) override;
    void itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts) override;
    void itemRemoved(const Akonadi::Item &item) override;
    void collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent) override;
    void collectionChanged(const Akonadi::Collection &collection) override;
    void collectionChanged(const Akonadi::Collection &collection, const QSet<QByteArray> &changedAttributes) override;
    void collectionMoved(const Akonadi::Collection &collection, const Akonadi::Collection &source, const Akonadi::Collection &destination) override;
    void collectionRemoved(const Akonadi::Collection &collection) override;

private:
    [[nodiscard]] Akonadi::Collection rootCollection() const;
    [[nodiscard]] Akonadi::Collection folderCollection(const QString &name) const;
    [[nodiscard]] Akonadi::Collection feedCollection(const Subscription &subscription) const;
    /** Returns the folder a collection stands for: empty for the root, std::nullopt for anything else. */
    [[nodiscard]] std::optional<QString> folderOf(const Akonadi::Collection &collection) const;

    void handleDownload(const Akonadi::Collection &collection, const QUrl &address, const FetchResult &result);
    /** Pages downloaded for full text in one update, newest articles first. */
    static constexpr int fullTextPerUpdate = 10;
    void storeArticles(const Akonadi::Collection &collection, const QUrl &address, const Feed &feed, const FetchResult &result);
    /**
     * Downloads the web pages of the newest articles without full text, at
     * most fullTextPerUpdate at once, and adds their main text to @p changes
     * (#460), then calls @p done with them. Failed pages are tried again on
     * the next update.
     */
    void addFullText(const Akonadi::Item::List &existing, const Akonadi::Item::List &changes, const std::function<void(const Akonadi::Item::List &)> &done);
    /** Saves @p status, and renames the feed to @p name when it is not empty. */
    void recordStatus(const Akonadi::Collection &collection, const QUrl &address, const FeedStatus &status, const QString &name = {});
    /** Returns @p title, or it with a number added, so no feed or folder beside @p address has it. */
    [[nodiscard]] QString uniqueTitle(const QString &title, const QUrl &address) const;
    /** Deletes a collection the resource cannot keep, reports why, and finishes the change. */
    void rejectCollection(const Akonadi::Collection &collection, const QString &reason);
    void saveStore();

    FeedStore mStore;
    FeedFetcher *const mFetcher;
    QTimer *const mUpdateTimer;
};
}
