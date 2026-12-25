/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "feedresource.h"

#include "articlesync.h"
#include "feedattribute.h"
#include "feedcredentials.h"
#include "feedresource_debug.h"
#include "readablecontent.h"

#include <Akonadi/AttributeFactory>
#include <Akonadi/CachePolicy>
#include <Akonadi/ChangeRecorder>
#include <Akonadi/CollectionDeleteJob>
#include <Akonadi/CollectionModifyJob>
#include <Akonadi/CollectionMoveJob>
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QHash>
#include <QStandardPaths>
#include <QStringDecoder>
#include <QTimer>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Feeds
{
namespace
{
QString storePath(const QString &identifier)
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/opus-mc/feeds/"_s + identifier + u".json"_s;
}

/**
 * Content types of the root and folders. Listing the article type as well lets
 * views filtered to articles show empty folders; articles added to them are
 * still refused, like articles added anywhere by hand.
 */
QStringList containerMimeTypes()
{
    return {Akonadi::Collection::mimeType(), QString(articleMimeType)};
}

Akonadi::CachePolicy keepForever()
{
    // Articles exist only in Akonadi, so nothing may expire, and updates run
    // on the resource's own schedule.
    Akonadi::CachePolicy policy;
    policy.setInheritFromParent(false);
    policy.setCacheTimeout(-1);
    policy.setIntervalCheckTime(-1);
    policy.setSyncOnDemand(false);
    policy.setLocalParts({QLatin1StringView(Akonadi::Item::FullPayload)});
    return policy;
}
} // namespace

FeedResource::FeedResource(const QString &id)
    : ResourceBase(id)
    , mStore(storePath(id))
    , mFetcher(new FeedFetcher(this))
    , mUpdateTimer(new QTimer(this))
{
    Akonadi::AttributeFactory::registerAttribute<FeedAttribute>();
    setName(i18nc("@title Akonadi resource name", "Local Feeds"));
    changeRecorder()->fetchCollection(true);
    changeRecorder()->itemFetchScope().fetchFullPayload(false);

    if (!mStore.load()) {
        qCWarning(FEEDRESOURCE_LOG) << "Cannot read the feed list" << storePath(id) << "- starting with an empty one";
    }

    const int minutes = KConfigGroup(config(), u"General"_s).readEntry("UpdateIntervalMinutes", defaultUpdateIntervalMinutes);
    mUpdateTimer->setInterval(std::chrono::minutes(std::max(1, minutes)));
    connect(mUpdateTimer, &QTimer::timeout, this, [this]() {
        synchronize();
    });
    mUpdateTimer->start();
}

FeedResource::~FeedResource() = default;

Akonadi::Collection FeedResource::rootCollection() const
{
    Akonadi::Collection root;
    root.setParentCollection(Akonadi::Collection::root());
    root.setRemoteId(rootRemoteId);
    root.setName(name());
    root.setContentMimeTypes(containerMimeTypes());
    root.setRights(Akonadi::Collection::CanCreateCollection);
    root.setCachePolicy(keepForever());
    return root;
}

Akonadi::Collection FeedResource::folderCollection(const QString &name) const
{
    Akonadi::Collection parent;
    parent.setRemoteId(rootRemoteId);
    Akonadi::Collection folder;
    folder.setParentCollection(parent);
    folder.setRemoteId(folderPrefix + name);
    folder.setName(name);
    folder.setContentMimeTypes(containerMimeTypes());
    folder.setRights(Akonadi::Collection::CanCreateCollection | Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection);
    folder.setCachePolicy(keepForever());
    return folder;
}

Akonadi::Collection FeedResource::feedCollection(const Subscription &subscription) const
{
    Akonadi::Collection parent;
    parent.setRemoteId(subscription.folder.isEmpty() ? QString(rootRemoteId) : folderPrefix + subscription.folder);
    Akonadi::Collection feed;
    feed.setParentCollection(parent);
    feed.setRemoteId(subscription.address.toString());
    feed.setName(subscription.title.isEmpty() ? subscription.address.host() : subscription.title);
    feed.setContentMimeTypes({articleMimeType});
    feed.setRights(Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection | Akonadi::Collection::CanChangeItem
                   | Akonadi::Collection::CanDeleteItem);
    feed.setCachePolicy(keepForever());
    feed.addAttribute(new FeedAttribute(subscription.address, subscription.status, subscription.user, subscription.settings));
    return feed;
}

std::optional<QString> FeedResource::folderOf(const Akonadi::Collection &collection) const
{
    if (collection.remoteId() == rootRemoteId) {
        return QString();
    }
    if (collection.remoteId().startsWith(folderPrefix)) {
        return collection.remoteId().mid(folderPrefix.size());
    }
    return std::nullopt;
}

void FeedResource::retrieveCollections()
{
    Akonadi::Collection::List collections{rootCollection()};
    const QStringList folders = mStore.folders();
    for (const QString &folder : folders) {
        collections.append(folderCollection(folder));
    }
    for (const Subscription &subscription : mStore.subscriptions()) {
        collections.append(feedCollection(subscription));
    }
    collectionsRetrieved(collections);
}

void FeedResource::retrieveItems(const Akonadi::Collection &collection)
{
    const QUrl address(collection.remoteId());
    const Subscription *subscription = mStore.find(address);
    if (!subscription) {
        // The root and folders hold no articles.
        itemsRetrieved({});
        return;
    }
    if (!subscription->settings.updates) {
        // Updates are paused for this feed; its articles stay as they are.
        itemsRetrievedIncremental({}, {});
        return;
    }
    const QByteArray etag = subscription->status.etag;
    const QByteArray lastModified = subscription->status.lastModified;
    const QString user = subscription->user;
    if (user.isEmpty()) {
        mFetcher->fetch(address, etag, lastModified, [this, collection, address](const FetchResult &result) {
            handleDownload(collection, address, result);
        });
        return;
    }
    // Read from the keychain for every update, so a changed password applies at once.
    FeedCredentials::readPassword(
        address,
        this,
        [this, collection, address, etag, lastModified, user](const std::optional<QString> &password, const QString &error) {
            if (!password) {
                FetchResult missing;
                missing.error = error;
                handleDownload(collection, address, missing);
                return;
            }
            mFetcher->fetch(address, etag, lastModified, Credentials{user, *password}, [this, collection, address](const FetchResult &result) {
                handleDownload(collection, address, result);
            });
        });
}

bool FeedResource::retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts)
{
    Q_UNUSED(items)
    Q_UNUSED(parts)
    // Articles are cached forever when they are stored; there is no other copy.
    cancelTask(i18nc("@info", "This article is only stored locally and its content is no longer available."));
    return true;
}

void FeedResource::handleDownload(const Akonadi::Collection &collection, const QUrl &address, const FetchResult &result)
{
    const Subscription *subscription = mStore.find(address);
    if (!subscription) {
        // Unsubscribed while downloading.
        itemsRetrieved({});
        return;
    }
    FeedStatus status = subscription->status;
    QString error = result.error;
    if (result.outcome == FetchResult::Outcome::Changed) {
        const std::optional<Feed> feed = parseFeed(result.body, result.finalAddress);
        if (feed) {
            storeArticles(collection, address, *feed, result);
            return;
        }
        error = i18nc("@info", "The address does not point to an RSS or Atom feed.");
    } else if (result.outcome == FetchResult::Outcome::NotModified) {
        status.lastUpdate = QDateTime::currentDateTimeUtc();
        status.errorCount = 0;
        status.lastError.clear();
        recordStatus(collection, address, status);
        itemsRetrievedIncremental({}, {});
        return;
    }
    ++status.errorCount;
    status.lastError = error;
    recordStatus(collection, address, status);
    cancelTask(error);
}

void FeedResource::storeArticles(const Akonadi::Collection &collection, const QUrl &address, const Feed &feed, const FetchResult &result)
{
    auto job = new Akonadi::ItemFetchJob(collection, this);
    // Read only what Akonadi already holds; asking this resource for missing
    // parts while it is busy with this update would never be answered.
    job->fetchScope().setCacheOnly(true);
    job->fetchScope().fetchFullPayload(true);
    job->fetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::None);
    connect(job, &KJob::result, this, [this, job, collection, address, feed, result]() {
        if (job->error()) {
            cancelTask(job->errorString());
            return;
        }
        if (const Subscription *subscription = mStore.find(address)) {
            FeedStatus status = subscription->status;
            status.lastUpdate = QDateTime::currentDateTimeUtc();
            status.errorCount = 0;
            status.lastError.clear();
            status.etag = result.etag;
            status.lastModified = result.lastModified;
            if (feed.link.isValid()) {
                status.site = feed.link;
            }
            QString name;
            if (subscription->title == address.toString() && !feed.title.trimmed().isEmpty()) {
                name = uniqueTitle(feed.title.trimmed(), address);
                mStore.renameSubscription(address, name);
            }
            recordStatus(collection, address, status, name);
        }
        const Subscription *current = mStore.find(address);
        const FeedSettings settings = current ? current->settings : FeedSettings();
        const Akonadi::Item::List changes = articleChanges(job->items(), feed, settings, QDateTime::currentDateTimeUtc());
        if (settings.fullText) {
            addFullText(job->items(), changes, [this](const Akonadi::Item::List &withText) {
                itemsRetrievedIncremental(withText, {});
            });
        } else {
            itemsRetrievedIncremental(changes, {});
        }
        const int keepRead = KConfigGroup(config(), u"General"_s).readEntry("KeepReadArticles", defaultKeepReadArticles);
        if (const Akonadi::Item::List purged = articlesToPurge(job->items(), feed, keepRead); !purged.isEmpty()) {
            auto purge = new Akonadi::ItemDeleteJob(purged, this);
            connect(purge, &KJob::result, this, [purge]() {
                if (purge->error()) {
                    qCWarning(FEEDRESOURCE_LOG) << "Cannot remove old read articles:" << purge->errorString();
                }
            });
        }
    });
}

void FeedResource::addFullText(const Akonadi::Item::List &existing,
                               const Akonadi::Item::List &changes,
                               const std::function<void(const Akonadi::Item::List &)> &done)
{
    // Changed articles first, as they carry the newest text, then the ones stored already.
    QHash<QString, Akonadi::Item> byId;
    QStringList order;
    for (const Akonadi::Item &item : changes) {
        byId.insert(item.remoteId(), item);
        order.append(item.remoteId());
    }
    struct Candidate {
        QString id;
        Article article;
        QDateTime date;
    };
    QList<Candidate> candidates;
    const auto consider = [&candidates](const Akonadi::Item &item) {
        if (!item.hasPayload<QByteArray>()) {
            return;
        }
        const std::optional<Article> article = decodeArticle(item.payload<QByteArray>());
        if (!article || !article->fullText.isEmpty() || !article->link.isValid()
            || (article->link.scheme() != "https"_L1 && article->link.scheme() != "http"_L1)) {
            return;
        }
        candidates.append({item.remoteId(), *article, article->published.isValid() ? article->published : article->updated});
    };
    for (const Akonadi::Item &item : changes) {
        consider(item);
    }
    for (const Akonadi::Item &item : existing) {
        if (!byId.contains(item.remoteId())) {
            consider(item);
        }
    }
    std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) {
        return a.date > b.date;
    });
    if (candidates.size() > fullTextPerUpdate) {
        candidates.resize(fullTextPerUpdate);
    }
    if (candidates.isEmpty()) {
        done(changes);
        return;
    }

    struct State {
        QHash<QString, Akonadi::Item> byId;
        QStringList order;
        int pending = 0;
    };
    auto state = std::make_shared<State>(State{byId, order, static_cast<int>(candidates.size())});
    QHash<QString, Akonadi::Item> stored;
    for (const Akonadi::Item &item : existing) {
        stored.insert(item.remoteId(), item);
    }
    const auto finishOne = [state, done]() {
        if (--state->pending > 0) {
            return;
        }
        Akonadi::Item::List result;
        for (const QString &id : std::as_const(state->order)) {
            result.append(state->byId.value(id));
        }
        done(result);
    };
    for (const Candidate &candidate : std::as_const(candidates)) {
        // Pages are fetched without the feed's password, which is only for the feed.
        mFetcher->fetch(candidate.article.link, {}, {}, [this, state, stored, candidate, finishOne](const FetchResult &result) {
            if (result.outcome == FetchResult::Outcome::Changed) {
                QStringDecoder decoder = QStringDecoder::decoderForHtml(result.body);
                const QString page = decoder.isValid() ? decoder.decode(result.body) : QString::fromUtf8(result.body);
                const QString text = readableContent(page, result.finalAddress.isValid() ? result.finalAddress : candidate.article.link);
                if (!text.isEmpty()) {
                    Article article = candidate.article;
                    article.fullText = text;
                    // The stored item, when the update did not change it, so its id and flags are kept.
                    Akonadi::Item item = state->byId.contains(candidate.id) ? state->byId.value(candidate.id) : stored.value(candidate.id);
                    item.setPayload(encodeArticle(article));
                    if (!state->byId.contains(candidate.id)) {
                        state->order.append(candidate.id);
                    }
                    state->byId.insert(candidate.id, item);
                }
            } else {
                qCDebug(FEEDRESOURCE_LOG) << "Cannot download an article's page for its full text:" << result.error;
            }
            finishOne();
        });
    }
}

void FeedResource::recordStatus(const Akonadi::Collection &collection, const QUrl &address, const FeedStatus &status, const QString &name)
{
    mStore.setStatus(address, status);
    saveStore();
    Akonadi::Collection updated(collection.id());
    if (!name.isEmpty()) {
        updated.setName(name);
    }
    const Subscription *subscription = mStore.find(address);
    updated.addAttribute(
        new FeedAttribute(address, status, subscription ? subscription->user : QString(), subscription ? subscription->settings : FeedSettings()));
    new Akonadi::CollectionModifyJob(updated, this);
}

QString FeedResource::uniqueTitle(const QString &title, const QUrl &address) const
{
    const Subscription *subscription = mStore.find(address);
    const QString folder = subscription ? subscription->folder : QString();
    QSet<QString> taken;
    for (const Subscription &other : mStore.subscriptions()) {
        if (other.address != address && other.folder == folder) {
            taken.insert(other.title);
        }
    }
    if (folder.isEmpty()) {
        const QStringList folders = mStore.folders();
        taken.unite(QSet<QString>(folders.cbegin(), folders.cend()));
    }
    QString candidate = title;
    for (int number = 2; taken.contains(candidate); ++number) {
        candidate = i18nc("@title feed name made unique, %1 is the feed title, %2 a number", "%1 (%2)", title, number);
    }
    return candidate;
}

void FeedResource::saveStore()
{
    if (!mStore.save()) {
        qCWarning(FEEDRESOURCE_LOG) << "Cannot save the feed list" << storePath(identifier());
    }
}

void FeedResource::rejectCollection(const Akonadi::Collection &collection, const QString &reason)
{
    Q_EMIT warning(reason);
    changeProcessed();
    new Akonadi::CollectionDeleteJob(collection, this);
}

void FeedResource::itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection)
{
    Q_UNUSED(collection)
    Q_EMIT warning(i18nc("@info", "Articles come from their feed and cannot be added by hand."));
    changeProcessed();
    new Akonadi::ItemDeleteJob(item, this);
}

void FeedResource::itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    // Read and starred are flags Akonadi already stored; nothing else is kept.
    changeCommitted(item);
}

void FeedResource::itemRemoved(const Akonadi::Item &item)
{
    Q_UNUSED(item)
    changeProcessed();
}

void FeedResource::collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent)
{
    const std::optional<QString> folder = folderOf(parent);
    if (!folder) {
        rejectCollection(collection, i18nc("@info", "Feeds and folders can only be added to Local Feeds or one of its folders."));
        return;
    }
    if (const auto *feed = collection.attribute<FeedAttribute>()) {
        if (!mStore.addSubscription(feed->address(), collection.name(), *folder)) {
            rejectCollection(
                collection,
                i18nc("@info", "Cannot subscribe to %1: use an http or https feed address that is not subscribed yet.", feed->address().toDisplayString()));
            return;
        }
        mStore.setUser(feed->address(), feed->user());
        mStore.setSettings(feed->address(), feed->settings());
        saveStore();
        Akonadi::Collection added = feedCollection(*mStore.find(feed->address()));
        added.setId(collection.id());
        added.setParentCollection(parent);
        changeCommitted(added);
        synchronizeCollection(collection.id());
        return;
    }
    if (!folder->isEmpty() || !mStore.addFolder(collection.name())) {
        rejectCollection(collection, i18nc("@info", "Folders can only be added directly to Local Feeds, each with a new name."));
        return;
    }
    saveStore();
    Akonadi::Collection added = folderCollection(collection.name());
    added.setId(collection.id());
    added.setParentCollection(parent);
    changeCommitted(added);
}

void FeedResource::collectionChanged(const Akonadi::Collection &collection)
{
    collectionChanged(collection, {});
}

void FeedResource::collectionChanged(const Akonadi::Collection &collection, const QSet<QByteArray> &changedAttributes)
{
    Q_UNUSED(changedAttributes)
    const QUrl address(collection.remoteId());
    if (const Subscription *subscription = mStore.find(address)) {
        mStore.renameSubscription(address, collection.name());
        const auto *feed = collection.attribute<FeedAttribute>();
        const bool credentialsChanged = feed && feed->user() != subscription->user;
        if (credentialsChanged) {
            mStore.setUser(address, feed->user());
        }
        // Feed settings apply from the next update.
        if (feed && feed->settings() != subscription->settings) {
            mStore.setSettings(address, feed->settings());
        }
        saveStore();
        changeCommitted(collection);
        if (credentialsChanged) {
            // Try again with the new user name and password.
            synchronizeCollection(collection.id());
        }
        return;
    }
    const std::optional<QString> folder = folderOf(collection);
    if (!folder || folder->isEmpty()) {
        changeCommitted(collection);
        return;
    }
    if (*folder != collection.name() && !mStore.renameFolder(*folder, collection.name())) {
        Q_EMIT warning(i18nc("@info", "Another folder is already called %1.", collection.name()));
        changeProcessed();
        Akonadi::Collection restored(collection.id());
        restored.setName(*folder);
        new Akonadi::CollectionModifyJob(restored, this);
        return;
    }
    saveStore();
    Akonadi::Collection renamed = collection;
    renamed.setRemoteId(folderPrefix + collection.name());
    changeCommitted(renamed);
}

void FeedResource::collectionMoved(const Akonadi::Collection &collection, const Akonadi::Collection &source, const Akonadi::Collection &destination)
{
    const std::optional<QString> folder = folderOf(destination);
    const QUrl address(collection.remoteId());
    if (!folder || !mStore.find(address) || !mStore.moveSubscription(address, *folder)) {
        Q_EMIT warning(i18nc("@info", "Only feeds can be moved, to Local Feeds or one of its folders."));
        changeProcessed();
        new Akonadi::CollectionMoveJob(collection, source, this);
        return;
    }
    saveStore();
    changeCommitted(collection);
}

void FeedResource::collectionRemoved(const Akonadi::Collection &collection)
{
    const QUrl address(collection.remoteId());
    if (const Subscription *subscription = mStore.find(address)) {
        if (!subscription->user.isEmpty()) {
            FeedCredentials::removePassword(address);
        }
        mStore.removeSubscription(address);
    } else if (const auto folder = folderOf(collection); folder && !folder->isEmpty()) {
        mStore.removeFolder(*folder);
    }
    saveStore();
    changeProcessed();
}
}

// No widgets: the resource has no configuration dialog.
AKONADI_RESOURCE_CORE_MAIN(OpusMC::Feeds::FeedResource)

#include "moc_feedresource.cpp"
