/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextcloudnotesresource.h"

#include "nextcloudnotesresource_debug.h"

#include <Akonadi/CachePolicy>
#include <Akonadi/ChangeRecorder>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>

#include <KConfigGroup>
#include <KLocalizedString>

#include <qt6keychain/keychain.h>

#include <QDBusConnection>
#include <QEventLoop>
#include <QSet>
#include <QTimer>

#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::NextcloudNotes
{
namespace
{
/** Seconds to stay offline after the server could not be reached. */
constexpr int retryAfterSeconds = 120;
/** Seconds to stay offline after the account stopped working, until the user fixes it. */
constexpr int brokenRetrySeconds = 900;
/** Seconds a listing serves the collections and items of one sync. */
constexpr int listingSeconds = 30;
/** Above this many changed notes, one listing with content is cheaper than one request each. */
constexpr int singleDownloads = 10;
constexpr QLatin1StringView noteMimeType{"text/markdown"};

Akonadi::CachePolicy keepForever()
{
    // Everything stays local for offline use; Akonadi syncs on this schedule
    // only while the resource is online.
    Akonadi::CachePolicy policy;
    policy.setInheritFromParent(false);
    policy.setCacheTimeout(-1);
    policy.setIntervalCheckTime(15);
    policy.setSyncOnDemand(false);
    policy.setLocalParts({QLatin1StringView(Akonadi::Item::FullPayload)});
    return policy;
}

QStringList contentTypes()
{
    return {Akonadi::Collection::mimeType(), QString(noteMimeType)};
}

/** The category and every category above it. */
QStringList withParents(const QString &category)
{
    QStringList result;
    const QStringList parts = category.split(u'/', Qt::SkipEmptyParts);
    for (int i = 1; i <= parts.size(); ++i) {
        result.append(parts.mid(0, i).join(u'/'));
    }
    return result;
}

bool isWithin(const QString &category, const QString &parent)
{
    return category == parent || category.startsWith(parent + u'/');
}

QString contentOf(const Akonadi::Item &item)
{
    return QString::fromUtf8(item.payloadData());
}

using Step = std::function<void(int index, const std::function<void()> &next)>;

/** Runs @p step for each index below @p count in turn, each once the one before calls next, then @p finished. */
void inTurn(int count, int index, const Step &step, const std::function<void()> &finished)
{
    if (index >= count) {
        finished();
        return;
    }
    step(index, [count, index, step, finished]() {
        inTurn(count, index + 1, step, finished);
    });
}
} // namespace

NextcloudNotesResource::NextcloudNotesResource(const QString &id)
    : ResourceBase(id)
{
    // Akonadi takes the resource offline without a network and replays the
    // changes made meanwhile once it is back.
    setNeedsNetwork(true);
    changeRecorder()->fetchCollection(true);
    changeRecorder()->itemFetchScope().fetchFullPayload(true);
    changeRecorder()->itemFetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::Parent);
    QDBusConnection::sessionBus().registerObject(u"/NextcloudNotes"_s, this, QDBusConnection::ExportScriptableSlots);
    loadPassword();
}

NextcloudNotesResource::~NextcloudNotesResource() = default;

QString NextcloudNotesResource::categoryOf(const QString &collectionRemoteId)
{
    return collectionRemoteId == rootRemoteId ? QString() : collectionRemoteId;
}

QString NextcloudNotesResource::notePath(const QString &category, const QString &title, qint64 id, const QSet<QString> &taken)
{
    QString name = title.trimmed();
    name.replace(u'/', u'-');
    if (name.isEmpty()) {
        name = QString::number(id);
    }
    const QString base = category.isEmpty() ? name : category + u'/' + name;
    const QString path = base + u".md"_s;
    return taken.contains(path) ? base + u" ("_s + QString::number(id) + u").md"_s : path;
}

qint64 NextcloudNotesResource::idOf(const QString &remoteRevision)
{
    return remoteRevision.section(u':', 0, 0).toLongLong();
}

QString NextcloudNotesResource::etagOf(const QString &remoteRevision)
{
    return remoteRevision.section(u':', 1);
}

QString NextcloudNotesResource::revision(const Note &note)
{
    return QString::number(note.id) + u':' + note.etag;
}

void NextcloudNotesResource::loadPassword()
{
    auto job = new QKeychain::ReadPasswordJob(QString(keychainService), this);
    job->setKey(identifier());
    connect(job, &QKeychain::Job::finished, this, [this, job]() {
        if (job->error() == QKeychain::NoError) {
            mPassword = job->textData();
        } else if (job->error() != QKeychain::EntryNotFound) {
            qCWarning(NEXTCLOUDNOTESRESOURCE_LOG) << "Cannot read the app password from the keychain:" << job->errorString();
        }
        mPasswordLoaded = true;
    });
    job->start();
}

void NextcloudNotesResource::configureAccount(const QString &server, const QString &user, const QString &appPassword)
{
    KConfigGroup general(config(), u"General"_s);
    general.writeEntry("ServerUrl", server);
    general.writeEntry("UserName", user);
    config()->sync();
    mClient.reset();
    forgetListing();
    if (!appPassword.isEmpty()) {
        mPassword = appPassword;
        mPasswordLoaded = true;
        auto job = new QKeychain::WritePasswordJob(QString(keychainService), this);
        job->setKey(identifier());
        job->setTextData(appPassword);
        connect(job, &QKeychain::Job::finished, this, [job]() {
            if (job->error() != QKeychain::NoError) {
                qCWarning(NEXTCLOUDNOTESRESOURCE_LOG) << "Cannot store the app password in the keychain; it is kept for this session only:"
                                                      << job->errorString();
            }
        });
        job->start();
    }
    Q_EMIT status(Idle, QString());
    synchronize();
}

Client *NextcloudNotesResource::client()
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
            const QString message = i18nc("@info", "Sign in to a Nextcloud account to use Nextcloud Notes.");
            Q_EMIT status(NotConfigured, message);
            cancelTask(message);
            return nullptr;
        }
        mClient = std::make_unique<Client>(Account{server, user, mPassword});
    }
    return mClient.get();
}

bool NextcloudNotesResource::handleTransientError(const Error &error)
{
    switch (error.kind) {
    case Error::Kind::None:
    case Error::Kind::Conflict:
    case Error::Kind::NotFound:
    case Error::Kind::Rejected:
        return false;
    case Error::Kind::Unreachable:
    case Error::Kind::Server:
        // Keep the task and any recorded change; try again once back online.
        qCInfo(NEXTCLOUDNOTESRESOURCE_LOG) << "Server unavailable, retrying later:" << error.message;
        deferTask();
        setTemporaryOffline(retryAfterSeconds);
        return true;
    case Error::Kind::Unauthorized:
    case Error::Kind::Insecure:
    case Error::Kind::Redirected:
    case Error::Kind::NotesMissing:
    case Error::Kind::InvalidResponse:
        // The account needs attention; nothing recorded is dropped meanwhile.
        Q_EMIT status(Broken, error.message);
        deferTask();
        setTemporaryOffline(brokenRetrySeconds);
        return true;
    }
    return false;
}

void NextcloudNotesResource::forgetListing()
{
    mListing.clear();
    mFullListing.clear();
    mListedAt = {};
    mFullListedAt = {};
}

void NextcloudNotesResource::listNotes(const std::function<void(const Error &, const QList<Note> &)> &done)
{
    if (mListedAt.isValid() && mListedAt.secsTo(QDateTime::currentDateTimeUtc()) < listingSeconds) {
        done({}, mListing);
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->notes({}, false, [this, done](const Error &error, const QList<Note> &notes) {
        if (!error) {
            mListing = notes;
            mListedAt = QDateTime::currentDateTimeUtc();
        }
        done(error, notes);
    });
}

void NextcloudNotesResource::listNotesWithContent(const std::function<void(const Error &, const QList<Note> &)> &done)
{
    if (mFullListedAt.isValid() && mFullListedAt.secsTo(QDateTime::currentDateTimeUtc()) < listingSeconds) {
        done({}, mFullListing);
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->notes({}, true, [this, done](const Error &error, const QList<Note> &notes) {
        if (!error) {
            mFullListing = notes;
            mFullListedAt = QDateTime::currentDateTimeUtc();
        }
        done(error, notes);
    });
}

QStringList NextcloudNotesResource::localCategories()
{
    return KConfigGroup(config(), u"General"_s).readEntry("LocalCategories", QStringList());
}

void NextcloudNotesResource::setLocalCategories(const QStringList &categories)
{
    KConfigGroup general(config(), u"General"_s);
    general.writeEntry("LocalCategories", categories);
    config()->sync();
}

Akonadi::Collection NextcloudNotesResource::rootCollection()
{
    const QUrl server(KConfigGroup(config(), u"General"_s).readEntry("ServerUrl", QString()));
    Akonadi::Collection root;
    root.setParentCollection(Akonadi::Collection::root());
    root.setRemoteId(rootRemoteId);
    root.setName(server.host().isEmpty() ? i18nc("@title notes source", "Nextcloud Notes")
                                         : i18nc("@title notes source, %1 is a server", "Nextcloud Notes (%1)", server.host()));
    root.setContentMimeTypes(contentTypes());
    root.setRights(Akonadi::Collection::CanCreateCollection | Akonadi::Collection::CanCreateItem | Akonadi::Collection::CanChangeItem
                   | Akonadi::Collection::CanDeleteItem);
    root.setCachePolicy(keepForever());
    return root;
}

Akonadi::Collection NextcloudNotesResource::categoryCollection(const QString &category) const
{
    Akonadi::Collection parent;
    parent.setRemoteId(category.contains(u'/') ? category.section(u'/', 0, -2) : QString(rootRemoteId));
    Akonadi::Collection collection;
    collection.setParentCollection(parent);
    collection.setRemoteId(category);
    collection.setName(category.section(u'/', -1));
    collection.setContentMimeTypes(contentTypes());
    collection.setRights(Akonadi::Collection::AllRights);
    collection.setCachePolicy(keepForever());
    return collection;
}

void NextcloudNotesResource::retrieveCollections()
{
    // A full sync starts from the server's current state.
    forgetListing();
    listNotes([this](const Error &error, const QList<Note> &notes) {
        if (error) {
            if (!handleTransientError(error)) {
                cancelTask(error.message);
            }
            return;
        }
        QSet<QString> onServer;
        for (const Note &note : notes) {
            for (const QString &category : withParents(note.category)) {
                onServer.insert(category);
            }
        }
        // Empty categories made here stay until a note goes in them.
        QStringList local = localCategories();
        local.removeIf([&onServer](const QString &category) {
            return onServer.contains(category);
        });
        setLocalCategories(local);
        QSet<QString> categories = onServer;
        for (const QString &category : std::as_const(local)) {
            for (const QString &each : withParents(category)) {
                categories.insert(each);
            }
        }
        QStringList sorted(categories.cbegin(), categories.cend());
        // Parents before their children.
        std::sort(sorted.begin(), sorted.end());
        Akonadi::Collection::List collections{rootCollection()};
        for (const QString &category : std::as_const(sorted)) {
            collections.append(categoryCollection(category));
        }
        collectionsRetrieved(collections);
    });
}

void NextcloudNotesResource::retrieveItems(const Akonadi::Collection &collection)
{
    const QString category = categoryOf(collection.remoteId());
    listNotes([this, collection, category](const Error &error, const QList<Note> &notes) {
        if (error) {
            if (!handleTransientError(error)) {
                cancelTask(error.message);
            }
            return;
        }
        // What is stored here already, to download only the notes that changed.
        auto local = new Akonadi::ItemFetchJob(collection, this);
        local->fetchScope().setCacheOnly(true);
        local->fetchScope().fetchFullPayload(false);
        local->fetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::None);
        connect(local, &KJob::result, this, [this, local, notes, category]() {
            if (local->error()) {
                cancelTask(local->errorString());
                return;
            }
            QHash<qint64, Akonadi::Item> stored;
            QSet<QString> taken;
            const Akonadi::Item::List items = local->items();
            for (const Akonadi::Item &item : items) {
                taken.insert(item.remoteId());
                if (const qint64 id = idOf(item.remoteRevision()); id > 0) {
                    stored.insert(id, item);
                }
            }
            QList<Note> changed;
            QSet<qint64> here;
            for (const Note &note : notes) {
                if (note.category != category) {
                    continue;
                }
                here.insert(note.id);
                const auto found = stored.constFind(note.id);
                if (found == stored.cend() || etagOf(found->remoteRevision()) != note.etag) {
                    changed.append(note);
                }
            }
            // Gone from the server, or moved to another category.
            Akonadi::Item::List removed;
            for (auto it = stored.cbegin(); it != stored.cend(); ++it) {
                if (!here.contains(it.key())) {
                    Akonadi::Item gone(it->id());
                    gone.setRemoteId(it->remoteId());
                    removed.append(gone);
                }
            }

            const auto deliver = [this, stored, taken, removed](const QList<Note> &downloaded) {
                QSet<QString> names = taken;
                Akonadi::Item::List items;
                for (const Note &note : downloaded) {
                    Akonadi::Item item{QString(noteMimeType)};
                    // A renamed note keeps its remote id, so it is not replaced while being edited.
                    const auto found = stored.constFind(note.id);
                    if (found != stored.cend()) {
                        item.setRemoteId(found->remoteId());
                    } else {
                        item.setRemoteId(notePath(note.category, note.title, note.id, names));
                        names.insert(item.remoteId());
                    }
                    item.setRemoteRevision(revision(note));
                    item.setPayloadFromData(note.content.toUtf8());
                    items.append(item);
                }
                itemsRetrievedIncremental(items, removed);
            };
            if (changed.isEmpty()) {
                deliver({});
                return;
            }
            if (changed.size() > singleDownloads) {
                listNotesWithContent([this, changed, deliver](const Error &error, const QList<Note> &all) {
                    if (error) {
                        if (!handleTransientError(error)) {
                            cancelTask(error.message);
                        }
                        return;
                    }
                    QSet<qint64> wanted;
                    for (const Note &note : changed) {
                        wanted.insert(note.id);
                    }
                    QList<Note> downloaded;
                    for (const Note &note : all) {
                        if (wanted.contains(note.id)) {
                            downloaded.append(note);
                        }
                    }
                    deliver(downloaded);
                });
                return;
            }
            // One at a time, then deliver them together.
            auto downloaded = std::make_shared<QList<Note>>();
            inTurn(
                static_cast<int>(changed.size()),
                0,
                [this, changed, downloaded](int index, const std::function<void()> &next) {
                    Client *api = client();
                    if (!api) {
                        return;
                    }
                    api->note(changed.at(index).id, [this, downloaded, next](const Error &error, const Note &note) {
                        if (error.kind == Error::Kind::NotFound) {
                            // Deleted since the listing; the next sync removes it.
                            next();
                            return;
                        }
                        if (error) {
                            if (!handleTransientError(error)) {
                                cancelTask(error.message);
                            }
                            return;
                        }
                        downloaded->append(note);
                        next();
                    });
                },
                [downloaded, deliver]() {
                    deliver(*downloaded);
                });
        });
    });
}

bool NextcloudNotesResource::retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    Client *api = client();
    if (!api) {
        return true;
    }
    // Notes are stored in full when they are synced; this brings one back if it was not.
    auto fetched = std::make_shared<Akonadi::Item::List>();
    inTurn(
        static_cast<int>(items.size()),
        0,
        [this, api, items, fetched](int index, const std::function<void()> &next) {
            const Akonadi::Item item = items.at(index);
            api->note(idOf(item.remoteRevision()), [this, item, fetched, next](const Error &error, const Note &note) {
                if (error) {
                    if (!handleTransientError(error)) {
                        cancelTask(error.message);
                    }
                    return;
                }
                Akonadi::Item filled = item;
                filled.setRemoteRevision(revision(note));
                filled.setPayloadFromData(note.content.toUtf8());
                fetched->append(filled);
                next();
            });
        },
        [this, fetched]() {
            itemsRetrieved(*fetched);
        });
    return true;
}

void NextcloudNotesResource::keepAsCopy(const QString &content, const QString &category)
{
    Client *api = client();
    if (!api) {
        return;
    }
    Note copy;
    copy.content = content;
    copy.category = category;
    api->createNote(copy, [this](const Error &error, const Note &) {
        if (error) {
            Q_EMIT warning(i18nc("@info %1 is the server's message", "A changed note could not be kept as a copy on Nextcloud: %1", error.message));
        }
        // The copy, and the server's version of the original, come with the next sync.
        forgetListing();
        synchronize();
    });
}

void NextcloudNotesResource::itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection)
{
    Client *api = client();
    if (!api) {
        return;
    }
    Note note;
    note.content = contentOf(item);
    note.category = categoryOf(collection.remoteId());
    api->createNote(note, [this, item](const Error &error, const Note &created) {
        if (error) {
            if (!handleTransientError(error)) {
                Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not accept the new note: %1", error.message));
                changeProcessed();
            }
            return;
        }
        forgetListing();
        Akonadi::Item stored = item;
        stored.setRemoteId(notePath(created.category, created.title, created.id, {}));
        stored.setRemoteRevision(revision(created));
        changeCommitted(stored);
    });
}

void NextcloudNotesResource::itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    if (!item.hasPayload()) {
        changeProcessed();
        return;
    }
    const qint64 id = idOf(item.remoteRevision());
    const QString category = categoryOf(item.parentCollection().remoteId());
    if (id <= 0) {
        // Never reached the server: send it as a new note.
        itemAdded(item, item.parentCollection());
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    Note note;
    note.id = id;
    note.etag = etagOf(item.remoteRevision());
    note.content = contentOf(item);
    note.category = category;
    api->updateNote(note, [this, item, note](const Error &error, const Note &saved) {
        if (error.kind == Error::Kind::Conflict || error.kind == Error::Kind::Rejected) {
            // Changed on the server meanwhile, or not ours to change: keep this version beside it.
            Q_EMIT warning(error.kind == Error::Kind::Conflict
                               ? i18nc("@info", "A note was changed on Nextcloud while it was edited here, so this version is kept as a separate note.")
                               : i18nc("@info %1 is the server's message",
                                       "Nextcloud did not accept a note change (%1), so it is kept as a separate note.",
                                       error.message));
            changeProcessed();
            keepAsCopy(note.content, error.kind == Error::Kind::Rejected ? QString() : note.category);
            return;
        }
        if (error.kind == Error::Kind::NotFound) {
            // Deleted on the server while edited here: the edit makes it a new note.
            Note again = note;
            again.id = 0;
            again.etag.clear();
            Client *api = client();
            if (!api) {
                return;
            }
            api->createNote(again, [this, item](const Error &error, const Note &created) {
                if (error) {
                    if (!handleTransientError(error)) {
                        Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not accept the note: %1", error.message));
                        changeProcessed();
                    }
                    return;
                }
                forgetListing();
                Akonadi::Item stored = item;
                stored.setRemoteRevision(revision(created));
                changeCommitted(stored);
            });
            return;
        }
        if (error) {
            if (!handleTransientError(error)) {
                Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not accept the note: %1", error.message));
                changeProcessed();
            }
            return;
        }
        forgetListing();
        Akonadi::Item stored = item;
        stored.setRemoteRevision(revision(saved));
        if (stored.remoteId().section(u'/', 0, -2) != note.category) {
            // Moved to another category: its path follows.
            stored.setRemoteId(notePath(note.category, saved.title, saved.id, {}));
        }
        changeCommitted(stored);
    });
}

void NextcloudNotesResource::itemRemoved(const Akonadi::Item &item)
{
    const qint64 id = idOf(item.remoteRevision());
    if (id <= 0) {
        changeProcessed();
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->deleteNote(id, [this](const Error &error) {
        if (error && error.kind != Error::Kind::NotFound) {
            if (handleTransientError(error)) {
                return;
            }
            Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not delete the note: %1", error.message));
        }
        forgetListing();
        changeProcessed();
    });
}

void NextcloudNotesResource::itemMoved(const Akonadi::Item &item, const Akonadi::Collection &source, const Akonadi::Collection &destination)
{
    Q_UNUSED(source)
    Akonadi::Item moved = item;
    moved.setParentCollection(destination);
    // The same request as a change, with the new category.
    itemChanged(moved, {});
}

void NextcloudNotesResource::collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent)
{
    const QString parentCategory = categoryOf(parent.remoteId());
    const QString name = collection.name().trimmed().replace(u'/', u'-');
    const QString category = parentCategory.isEmpty() ? name : parentCategory + u'/' + name;
    if (name.isEmpty()) {
        Q_EMIT warning(i18nc("@info", "A notes folder needs a name."));
        changeProcessed();
        return;
    }
    // Nextcloud keeps a category only while it holds a note; remember it until then.
    QStringList local = localCategories();
    if (!local.contains(category)) {
        local.append(category);
        setLocalCategories(local);
    }
    Akonadi::Collection added = collection;
    added.setRemoteId(category);
    changeCommitted(added);
}

void NextcloudNotesResource::moveCategory(const QString &from, const QString &to, const std::function<void(const Error &)> &done)
{
    forgetListing();
    listNotesWithContent([this, from, to, done](const Error &error, const QList<Note> &notes) {
        if (error) {
            done(error);
            return;
        }
        QList<Note> moving;
        for (const Note &note : notes) {
            if (isWithin(note.category, from)) {
                Note moved = note;
                moved.category = to + note.category.mid(from.size());
                moving.append(moved);
            }
        }
        inTurn(
            static_cast<int>(moving.size()),
            0,
            [this, moving, done](int index, const std::function<void()> &next) {
                Client *api = client();
                if (!api) {
                    return;
                }
                api->updateNote(moving.at(index), [done, next](const Error &error, const Note &) {
                    if (error && error.kind != Error::Kind::NotFound) {
                        done(error);
                        return;
                    }
                    next();
                });
            },
            [done]() {
                done({});
            });
    });
}

void NextcloudNotesResource::collectionChanged(const Akonadi::Collection &collection)
{
    const QString from = categoryOf(collection.remoteId());
    if (from.isEmpty()) {
        changeCommitted(collection);
        return;
    }
    const QString name = collection.name().trimmed().replace(u'/', u'-');
    const QString to = from.contains(u'/') ? from.section(u'/', 0, -2) + u'/' + name : name;
    if (name.isEmpty() || to == from) {
        changeCommitted(collection);
        return;
    }
    moveCategory(from, to, [this, collection, from, to](const Error &error) {
        if (error) {
            if (!handleTransientError(error)) {
                Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not rename the notes folder: %1", error.message));
                changeProcessed();
                synchronizeCollectionTree();
            }
            return;
        }
        QStringList local = localCategories();
        for (QString &category : local) {
            if (isWithin(category, from)) {
                category = to + category.mid(from.size());
            }
        }
        setLocalCategories(local);
        Akonadi::Collection renamed = collection;
        renamed.setRemoteId(to);
        changeCommitted(renamed);
        // The folders below it and their notes take the new path.
        forgetListing();
        synchronize();
    });
}

void NextcloudNotesResource::collectionRemoved(const Akonadi::Collection &collection)
{
    const QString category = categoryOf(collection.remoteId());
    QStringList local = localCategories();
    local.removeIf([&category](const QString &each) {
        return isWithin(each, category);
    });
    setLocalCategories(local);
    if (category.isEmpty()) {
        changeProcessed();
        return;
    }
    forgetListing();
    listNotes([this, category](const Error &error, const QList<Note> &notes) {
        if (error) {
            if (!handleTransientError(error)) {
                Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not delete the notes folder: %1", error.message));
                changeProcessed();
            }
            return;
        }
        QList<qint64> deleting;
        for (const Note &note : notes) {
            if (isWithin(note.category, category)) {
                deleting.append(note.id);
            }
        }
        // Nextcloud keeps deleted notes in its trash bin.
        inTurn(
            static_cast<int>(deleting.size()),
            0,
            [this, deleting](int index, const std::function<void()> &next) {
                Client *api = client();
                if (!api) {
                    return;
                }
                api->deleteNote(deleting.at(index), [this, next](const Error &error) {
                    if (error && error.kind != Error::Kind::NotFound) {
                        if (!handleTransientError(error)) {
                            Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not delete a note: %1", error.message));
                            changeProcessed();
                        }
                        return;
                    }
                    next();
                });
            },
            [this]() {
                forgetListing();
                changeProcessed();
            });
    });
}
} // namespace OpusMC::NextcloudNotes

AKONADI_RESOURCE_CORE_MAIN(OpusMC::NextcloudNotes::NextcloudNotesResource)

#include "moc_nextcloudnotesresource.cpp"
