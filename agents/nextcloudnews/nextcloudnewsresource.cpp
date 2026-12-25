/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextcloudnewsresource.h"

#include "articlesync.h"
#include "feedattribute.h"
#include "nextcloudnewsresource_debug.h"

#include <Akonadi/AttributeFactory>
#include <Akonadi/CachePolicy>
#include <Akonadi/ChangeRecorder>
#include <Akonadi/CollectionDeleteJob>
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchScope>

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>

#include <qt6keychain/keychain.h>

#include <QDBusConnection>
#include <QEventLoop>
#include <QTimer>

using namespace Qt::Literals::StringLiterals;
using OpusMC::Feeds::FeedAttribute;
using OpusMC::Feeds::FeedStatus;

namespace OpusMC::NextcloudNews
{
namespace
{
/** Seconds to stay offline after the server could not be reached. */
constexpr int retryAfterSeconds = 120;
/** Seconds to stay offline after the account stopped working, until the user fixes it. */
constexpr int brokenRetrySeconds = 900;
const QByteArray readFlag("\\SEEN");
const QByteArray starredFlag("\\FLAGGED");

Akonadi::CachePolicy keepForever()
{
    // Everything stays local for offline use; Akonadi updates feeds on this
    // schedule only while the resource is online.
    Akonadi::CachePolicy policy;
    policy.setInheritFromParent(false);
    policy.setCacheTimeout(-1);
    policy.setIntervalCheckTime(30);
    policy.setSyncOnDemand(false);
    policy.setLocalParts({QLatin1StringView(Akonadi::Item::FullPayload)});
    return policy;
}

QStringList containerMimeTypes()
{
    return {Akonadi::Collection::mimeType(), QString(OpusMC::Feeds::articleMimeType)};
}

Akonadi::Item toAkonadi(const Item &item)
{
    Akonadi::Item result;
    result.setMimeType(OpusMC::Feeds::articleMimeType);
    result.setRemoteId(QString::number(item.id));
    result.setPayload(OpusMC::Feeds::encodeArticle(toArticle(item)));
    // Record flags as added or removed, not as a replacement set: Akonadi
    // applies only added and removed flags when it merges a synced item, and
    // this also clears flags another client removed on the server.
    if (item.unread) {
        result.clearFlag(readFlag);
    } else {
        result.setFlag(readFlag);
    }
    if (item.starred) {
        result.setFlag(starredFlag);
    } else {
        result.clearFlag(starredFlag);
    }
    return result;
}

QString stampKey(qint64 feedId)
{
    return QString::number(feedId);
}
} // namespace

NextcloudNewsResource::NextcloudNewsResource(const QString &id)
    : ResourceBase(id)
{
    Akonadi::AttributeFactory::registerAttribute<FeedAttribute>();
    // Akonadi takes the resource offline without a network and replays the
    // changes made meanwhile once it is back.
    setNeedsNetwork(true);
    changeRecorder()->fetchCollection(true);
    changeRecorder()->itemFetchScope().fetchFullPayload(false);
    QDBusConnection::sessionBus().registerObject(u"/NextcloudNews"_s, this, QDBusConnection::ExportScriptableSlots);
    loadPassword();
}

NextcloudNewsResource::~NextcloudNewsResource() = default;

void NextcloudNewsResource::loadPassword()
{
    auto job = new QKeychain::ReadPasswordJob(QString(keychainService), this);
    job->setKey(identifier());
    connect(job, &QKeychain::Job::finished, this, [this, job]() {
        if (job->error() == QKeychain::NoError) {
            mPassword = job->textData();
        } else if (job->error() != QKeychain::EntryNotFound) {
            qCWarning(NEXTCLOUDNEWSRESOURCE_LOG) << "Cannot read the app password from the keychain:" << job->errorString();
        }
        mPasswordLoaded = true;
    });
    job->start();
}

void NextcloudNewsResource::configureAccount(const QString &server, const QString &user, const QString &appPassword)
{
    KConfigGroup general(config(), u"General"_s);
    general.writeEntry("ServerUrl", server);
    general.writeEntry("UserName", user);
    config()->sync();
    mClient.reset();
    if (appPassword.isEmpty()) {
        // Only the address or user changed: the stored app password stays.
        Q_EMIT status(Idle, QString());
        synchronize();
        return;
    }
    mPassword = appPassword;
    mPasswordLoaded = true;
    auto job = new QKeychain::WritePasswordJob(QString(keychainService), this);
    job->setKey(identifier());
    job->setTextData(appPassword);
    connect(job, &QKeychain::Job::finished, this, [job]() {
        if (job->error() != QKeychain::NoError) {
            qCWarning(NEXTCLOUDNEWSRESOURCE_LOG) << "Cannot store the app password in the keychain; it is kept for this session only:" << job->errorString();
        }
    });
    job->start();
    Q_EMIT status(Idle, QString());
    synchronize();
}

Client *NextcloudNewsResource::client()
{
    if (!mPasswordLoaded) {
        // The keychain answers asynchronously, usually at once; wait for it briefly.
        QEventLoop loop;
        QTimer poll;
        connect(&poll, &QTimer::timeout, &loop, [this, &loop]() {
            if (mPasswordLoaded) {
                loop.quit();
            }
        });
        QTimer::singleShot(10000, &loop, &QEventLoop::quit);
        poll.start(50);
        loop.exec();
    }
    if (!mClient) {
        const KConfigGroup general(config(), u"General"_s);
        const QUrl server(general.readEntry("ServerUrl", QString()));
        const QString user = general.readEntry("UserName", QString());
        if (!server.isValid() || user.isEmpty() || mPassword.isEmpty()) {
            const QString message = i18nc("@info", "Sign in to a Nextcloud account to use Nextcloud News.");
            Q_EMIT status(NotConfigured, message);
            cancelTask(message);
            return nullptr;
        }
        mClient = std::make_unique<Client>(Account{server, user, mPassword});
    }
    return mClient.get();
}

bool NextcloudNewsResource::handleTransientError(const Error &error)
{
    switch (error.kind) {
    case Error::Kind::None:
    case Error::Kind::Rejected:
        return false;
    case Error::Kind::Unreachable:
    case Error::Kind::Server:
        // Keep the task and any recorded change; try again once back online.
        qCInfo(NEXTCLOUDNEWSRESOURCE_LOG) << "Server unavailable, retrying later:" << error.message;
        deferTask();
        setTemporaryOffline(retryAfterSeconds);
        return true;
    case Error::Kind::Unauthorized:
    case Error::Kind::Insecure:
    case Error::Kind::Redirected:
    case Error::Kind::NewsMissing:
    case Error::Kind::InvalidResponse:
        // The account needs attention; nothing recorded is dropped meanwhile.
        Q_EMIT status(Broken, error.message);
        deferTask();
        setTemporaryOffline(brokenRetrySeconds);
        return true;
    }
    return false;
}

void NextcloudNewsResource::refuseChange(const QString &reason)
{
    Q_EMIT warning(reason);
    changeProcessed();
    // Bring back the server's state.
    synchronizeCollectionTree();
}

void NextcloudNewsResource::refuseCollection(const Akonadi::Collection &collection, const QString &reason)
{
    Q_EMIT warning(reason);
    changeProcessed();
    new Akonadi::CollectionDeleteJob(collection, this);
}

qint64 NextcloudNewsResource::idFrom(const QString &remoteId, QLatin1StringView prefix)
{
    return remoteId.startsWith(prefix) ? remoteId.mid(prefix.size()).toLongLong() : 0;
}

Akonadi::Collection NextcloudNewsResource::rootCollection()
{
    const QUrl server(KConfigGroup(config(), u"General"_s).readEntry("ServerUrl", QString()));
    Akonadi::Collection root;
    root.setParentCollection(Akonadi::Collection::root());
    root.setRemoteId(rootRemoteId);
    root.setName(server.host().isEmpty() ? i18nc("@title news source", "Nextcloud News")
                                         : i18nc("@title news source, %1 is a server", "Nextcloud News (%1)", server.host()));
    root.setContentMimeTypes(containerMimeTypes());
    root.setRights(Akonadi::Collection::CanCreateCollection);
    root.setCachePolicy(keepForever());
    return root;
}

Akonadi::Collection NextcloudNewsResource::folderCollection(const Folder &folder) const
{
    Akonadi::Collection parent;
    parent.setRemoteId(rootRemoteId);
    Akonadi::Collection collection;
    collection.setParentCollection(parent);
    collection.setRemoteId(folderPrefix + QString::number(folder.id));
    collection.setName(folder.name);
    collection.setContentMimeTypes(containerMimeTypes());
    collection.setRights(Akonadi::Collection::CanCreateCollection | Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection);
    collection.setCachePolicy(keepForever());
    return collection;
}

Akonadi::Collection NextcloudNewsResource::feedCollection(const Feed &feed) const
{
    Akonadi::Collection parent;
    parent.setRemoteId(feed.folderId > 0 ? folderPrefix + QString::number(feed.folderId) : QString(rootRemoteId));
    Akonadi::Collection collection;
    collection.setParentCollection(parent);
    collection.setRemoteId(feedPrefix + QString::number(feed.id));
    collection.setName(feed.title.isEmpty() ? feed.url.host() : feed.title);
    collection.setContentMimeTypes({QString(OpusMC::Feeds::articleMimeType)});
    // Articles belong to the server: they can be marked, not added or deleted.
    collection.setRights(Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection | Akonadi::Collection::CanChangeItem);
    collection.setCachePolicy(keepForever());
    FeedStatus status;
    status.errorCount = feed.updateErrorCount;
    status.lastError = feed.lastUpdateError;
    status.site = feed.link;
    // The server's per-feed order, which the reader follows; it is changed on the server.
    OpusMC::Feeds::FeedSettings settings;
    settings.order = feed.ordering == 1 ? OpusMC::Feeds::FeedOrder::OldestFirst
        : feed.ordering == 2            ? OpusMC::Feeds::FeedOrder::NewestFirst
                                        : OpusMC::Feeds::FeedOrder::Default;
    collection.addAttribute(new FeedAttribute(feed.url, status, QString(), settings));
    return collection;
}

void NextcloudNewsResource::retrieveCollections()
{
    Client *api = client();
    if (!api) {
        return;
    }
    api->folders([this, api](const Error &error, const QList<Folder> &folders) {
        if (error) {
            if (!handleTransientError(error)) {
                cancelTask(error.message);
            }
            return;
        }
        api->feeds([this, folders](const Error &error, const FeedList &feeds) {
            if (error) {
                if (!handleTransientError(error)) {
                    cancelTask(error.message);
                }
                return;
            }
            Akonadi::Collection::List collections{rootCollection()};
            for (const Folder &folder : folders) {
                collections.append(folderCollection(folder));
            }
            for (const Feed &feed : feeds.feeds) {
                collections.append(feedCollection(feed));
            }
            collectionsRetrieved(collections);
        });
    });
}

void NextcloudNewsResource::retrieveItems(const Akonadi::Collection &collection)
{
    const qint64 feedId = idFrom(collection.remoteId(), feedPrefix);
    if (feedId <= 0) {
        // The root and folders hold no articles.
        itemsRetrieved({});
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    const qint64 stamp = KConfigGroup(config(), u"Stamps"_s).readEntry(stampKey(feedId), qint64(0));
    const auto store = [this, feedId, stamp](const Error &error, const QList<Item> &items) {
        if (error) {
            if (!handleTransientError(error)) {
                cancelTask(error.message);
            }
            return;
        }
        Akonadi::Item::List changed;
        qint64 newest = stamp;
        for (const Item &item : items) {
            changed.append(toAkonadi(item));
            newest = std::max(newest, item.lastModified);
        }
        itemsRetrievedIncremental(changed, {});
        if (newest != stamp) {
            KConfigGroup stamps(config(), u"Stamps"_s);
            stamps.writeEntry(stampKey(feedId), newest);
            config()->sync();
        }
    };
    if (stamp == 0) {
        // First download: every article, so the feed is complete offline.
        ItemQuery query;
        query.type = ItemQuery::Type::Feed;
        query.id = feedId;
        query.batchSize = -1;
        api->items(query, store);
    } else {
        api->updatedItems(stamp, ItemQuery::Type::Feed, feedId, store);
    }
}

bool NextcloudNewsResource::retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts)
{
    Q_UNUSED(items)
    Q_UNUSED(parts)
    // Articles are stored in full when they are downloaded and never expire.
    cancelTask(i18nc("@info", "This article is no longer stored locally; it returns with the next update if the server still has it."));
    return true;
}

void NextcloudNewsResource::itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection)
{
    Q_UNUSED(collection)
    Q_EMIT warning(i18nc("@info", "Articles come from their feed and cannot be added by hand."));
    changeProcessed();
    new Akonadi::ItemDeleteJob(item, this);
}

void NextcloudNewsResource::itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    Client *api = client();
    if (!api) {
        return;
    }
    const qint64 id = item.remoteId().toLongLong();
    if (id <= 0) {
        changeCommitted(item);
        return;
    }
    // Send the item's current state, so changes made offline arrive as they are now.
    const ItemChange read = item.hasFlag(readFlag) ? ItemChange::Read : ItemChange::Unread;
    const ItemChange star = item.hasFlag(starredFlag) ? ItemChange::Star : ItemChange::Unstar;
    api->changeItems(read, {id}, [this, api, item, id, star](const Error &error) {
        if (error) {
            if (!handleTransientError(error)) {
                refuseChange(i18nc("@info %1 is the server's message", "Nextcloud did not accept the article change: %1", error.message));
            }
            return;
        }
        api->changeItems(star, {id}, [this, item](const Error &error) {
            if (error) {
                if (!handleTransientError(error)) {
                    refuseChange(i18nc("@info %1 is the server's message", "Nextcloud did not accept the article change: %1", error.message));
                }
                return;
            }
            changeCommitted(item);
        });
    });
}

void NextcloudNewsResource::itemRemoved(const Akonadi::Item &item)
{
    Q_UNUSED(item)
    // Users cannot delete articles (no CanDeleteItem); this is local cleanup only.
    changeProcessed();
}

void NextcloudNewsResource::collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent)
{
    const bool parentIsRoot = parent.remoteId() == rootRemoteId;
    const qint64 parentFolder = idFrom(parent.remoteId(), folderPrefix);
    if (!parentIsRoot && parentFolder <= 0) {
        refuseCollection(collection, i18nc("@info", "Feeds and folders can only be added to the account or one of its folders."));
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    if (const auto *attribute = collection.attribute<FeedAttribute>()) {
        api->addFeed(attribute->address(), parentFolder, [this, collection, parent](const Error &error, const Feed &feed) {
            if (error) {
                if (!handleTransientError(error)) {
                    refuseCollection(collection, i18nc("@info %1 is the server's message", "Nextcloud could not subscribe to the feed: %1", error.message));
                }
                return;
            }
            Akonadi::Collection added = feedCollection(feed);
            added.setId(collection.id());
            added.setParentCollection(parent);
            changeCommitted(added);
            synchronizeCollection(collection.id());
        });
        return;
    }
    if (!parentIsRoot) {
        refuseCollection(collection, i18nc("@info", "Nextcloud News folders cannot contain folders."));
        return;
    }
    api->createFolder(collection.name(), [this, collection, parent](const Error &error, const Folder &folder) {
        if (error) {
            if (!handleTransientError(error)) {
                refuseCollection(collection, i18nc("@info %1 is the server's message", "Nextcloud could not create the folder: %1", error.message));
            }
            return;
        }
        Akonadi::Collection added = folderCollection(folder);
        added.setId(collection.id());
        added.setParentCollection(parent);
        changeCommitted(added);
    });
}

void NextcloudNewsResource::collectionChanged(const Akonadi::Collection &collection)
{
    collectionChanged(collection, {});
}

void NextcloudNewsResource::collectionChanged(const Akonadi::Collection &collection, const QSet<QByteArray> &changedAttributes)
{
    Q_UNUSED(changedAttributes)
    const qint64 folderId = idFrom(collection.remoteId(), folderPrefix);
    const qint64 feedId = idFrom(collection.remoteId(), feedPrefix);
    if (folderId <= 0 && feedId <= 0) {
        changeCommitted(collection);
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    const auto done = [this, collection](const Error &error) {
        if (error) {
            if (!handleTransientError(error)) {
                refuseChange(i18nc("@info %1 is the server's message", "Nextcloud could not rename it: %1", error.message));
            }
            return;
        }
        changeCommitted(collection);
    };
    if (folderId > 0) {
        api->renameFolder(folderId, collection.name(), done);
    } else {
        api->renameFeed(feedId, collection.name(), done);
    }
}

void NextcloudNewsResource::collectionMoved(const Akonadi::Collection &collection, const Akonadi::Collection &source, const Akonadi::Collection &destination)
{
    Q_UNUSED(source)
    const qint64 feedId = idFrom(collection.remoteId(), feedPrefix);
    const bool toRoot = destination.remoteId() == rootRemoteId;
    const qint64 folderId = idFrom(destination.remoteId(), folderPrefix);
    if (feedId <= 0 || (!toRoot && folderId <= 0)) {
        refuseChange(i18nc("@info", "Only feeds can be moved, to the account or one of its folders."));
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->moveFeed(feedId, folderId, [this, collection](const Error &error) {
        if (error) {
            if (!handleTransientError(error)) {
                refuseChange(i18nc("@info %1 is the server's message", "Nextcloud could not move the feed: %1", error.message));
            }
            return;
        }
        changeCommitted(collection);
    });
}

void NextcloudNewsResource::collectionRemoved(const Akonadi::Collection &collection)
{
    const qint64 folderId = idFrom(collection.remoteId(), folderPrefix);
    const qint64 feedId = idFrom(collection.remoteId(), feedPrefix);
    if (folderId <= 0 && feedId <= 0) {
        changeProcessed();
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    const auto done = [this](const Error &error) {
        if (error && error.httpStatus != 404 && handleTransientError(error)) {
            return;
        }
        if (error && error.httpStatus != 404) {
            refuseChange(i18nc("@info %1 is the server's message", "Nextcloud could not delete it: %1", error.message));
            return;
        }
        changeProcessed();
    };
    if (folderId > 0) {
        api->deleteFolder(folderId, done);
    } else {
        KConfigGroup stamps(config(), u"Stamps"_s);
        stamps.deleteEntry(stampKey(feedId));
        api->deleteFeed(feedId, done);
    }
}
} // namespace OpusMC::NextcloudNews

AKONADI_RESOURCE_CORE_MAIN(OpusMC::NextcloudNews::NextcloudNewsResource)

#include "moc_nextcloudnewsresource.cpp"
