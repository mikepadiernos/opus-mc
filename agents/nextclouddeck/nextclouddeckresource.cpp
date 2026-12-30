/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextclouddeckresource.h"

#include "nextclouddeckresource_debug.h"

#include <Akonadi/CachePolicy>
#include <Akonadi/ChangeRecorder>
#include <Akonadi/CollectionColorAttribute>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>

#include <KCalendarCore/CalFormat>
#include <KConfigGroup>
#include <KLocalizedString>

#include <qt6keychain/keychain.h>

#include <QColor>
#include <QDBusConnection>
#include <QEventLoop>
#include <QHash>
#include <QSet>
#include <QTimer>

#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::NextcloudDeck
{
namespace
{
/** Seconds to stay offline after the server could not be reached. */
constexpr int retryAfterSeconds = 120;
/** Seconds to stay offline after the account stopped working, until the user fixes it. */
constexpr int brokenRetrySeconds = 900;
/** A new board's color: Nextcloud's blue. */
constexpr QLatin1StringView boardColor{"0082c9"};
/** A label made for a new category. */
constexpr QLatin1StringView labelColor{"31CC7C"};
/** Marks a revision whose payload is the local one, so the next sync brings the server's. */
constexpr QLatin1StringView sentEtag{"sent"};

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

QString todoMimeType()
{
    return KCalendarCore::Todo::todoMimeType();
}

qint64 boardIdOf(const Akonadi::Collection &collection)
{
    return collection.remoteId() == NextcloudDeckResource::rootRemoteId ? 0 : collection.remoteId().toLongLong();
}

KCalendarCore::Todo::Ptr todoOf(const Akonadi::Item &item)
{
    return item.hasPayload() ? todoFromICal(item.payloadData()) : KCalendarCore::Todo::Ptr();
}

bool sameTitle(const QString &left, const QString &right)
{
    return left.trimmed().compare(right.trimmed(), Qt::CaseInsensitive) == 0;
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

NextcloudDeckResource::NextcloudDeckResource(const QString &id)
    : ResourceBase(id)
{
    // Akonadi takes the resource offline without a network and replays the
    // changes made meanwhile once it is back.
    setNeedsNetwork(true);
    changeRecorder()->fetchCollection(true);
    changeRecorder()->itemFetchScope().fetchFullPayload(true);
    changeRecorder()->itemFetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::Parent);
    QDBusConnection::sessionBus().registerObject(u"/NextcloudDeck"_s, this, QDBusConnection::ExportScriptableSlots);
    loadPassword();
}

NextcloudDeckResource::~NextcloudDeckResource() = default;

void NextcloudDeckResource::loadPassword()
{
    auto job = new QKeychain::ReadPasswordJob(QString(keychainService), this);
    job->setKey(identifier());
    connect(job, &QKeychain::Job::finished, this, [this, job]() {
        if (job->error() == QKeychain::NoError) {
            mPassword = job->textData();
        } else if (job->error() != QKeychain::EntryNotFound) {
            qCWarning(NEXTCLOUDDECKRESOURCE_LOG) << "Cannot read the app password from the keychain:" << job->errorString();
        }
        mPasswordLoaded = true;
    });
    job->start();
}

void NextcloudDeckResource::configureAccount(const QString &server, const QString &user, const QString &appPassword)
{
    KConfigGroup general(config(), u"General"_s);
    general.writeEntry("ServerUrl", server);
    general.writeEntry("UserName", user);
    config()->sync();
    mClient.reset();
    if (!appPassword.isEmpty()) {
        mPassword = appPassword;
        mPasswordLoaded = true;
        auto job = new QKeychain::WritePasswordJob(QString(keychainService), this);
        job->setKey(identifier());
        job->setTextData(appPassword);
        connect(job, &QKeychain::Job::finished, this, [job]() {
            if (job->error() != QKeychain::NoError) {
                qCWarning(NEXTCLOUDDECKRESOURCE_LOG) << "Cannot store the app password in the keychain; it is kept for this session only:"
                                                     << job->errorString();
            }
        });
        job->start();
    }
    Q_EMIT status(Idle, QString());
    synchronize();
}

Client *NextcloudDeckResource::client()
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
            const QString message = i18nc("@info", "Sign in to a Nextcloud account to use Nextcloud Deck.");
            Q_EMIT status(NotConfigured, message);
            cancelTask(message);
            return nullptr;
        }
        mClient = std::make_unique<Client>(Account{server, user, mPassword});
    }
    return mClient.get();
}

bool NextcloudDeckResource::handleTransientError(const Error &error)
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
        qCInfo(NEXTCLOUDDECKRESOURCE_LOG) << "Server unavailable, retrying later:" << error.message;
        deferTask();
        setTemporaryOffline(retryAfterSeconds);
        return true;
    case Error::Kind::Unauthorized:
    case Error::Kind::Insecure:
    case Error::Kind::Redirected:
    case Error::Kind::DeckMissing:
    case Error::Kind::InvalidResponse:
        // The account needs attention; nothing recorded is dropped meanwhile.
        Q_EMIT status(Broken, error.message);
        deferTask();
        setTemporaryOffline(brokenRetrySeconds);
        return true;
    }
    return false;
}

void NextcloudDeckResource::changeFailed(const Error &error, const QString &message)
{
    if (handleTransientError(error)) {
        return;
    }
    Q_EMIT warning(message);
    changeProcessed();
}

QString NextcloudDeckResource::host()
{
    return QUrl(KConfigGroup(config(), u"General"_s).readEntry("ServerUrl", QString())).host();
}

Akonadi::Collection NextcloudDeckResource::rootCollection()
{
    const QString server = host();
    Akonadi::Collection root;
    root.setParentCollection(Akonadi::Collection::root());
    root.setRemoteId(rootRemoteId);
    root.setName(server.isEmpty() ? i18nc("@title task source", "Nextcloud Deck") : i18nc("@title task source, %1 is a server", "Nextcloud Deck (%1)", server));
    root.setContentMimeTypes({Akonadi::Collection::mimeType()});
    root.setRights(Akonadi::Collection::CanCreateCollection);
    root.setCachePolicy(keepForever());
    return root;
}

Akonadi::Collection NextcloudDeckResource::boardCollection(const Board &board) const
{
    Akonadi::Collection parent;
    parent.setRemoteId(rootRemoteId);
    Akonadi::Collection collection;
    collection.setParentCollection(parent);
    collection.setRemoteId(QString::number(board.id));
    collection.setRemoteRevision(board.etag);
    collection.setName(board.title);
    collection.setContentMimeTypes({todoMimeType()});
    Akonadi::Collection::Rights rights = Akonadi::Collection::ReadOnly;
    if (board.canEdit) {
        rights |= Akonadi::Collection::CanCreateItem | Akonadi::Collection::CanChangeItem | Akonadi::Collection::CanDeleteItem;
    }
    if (board.canManage) {
        rights |= Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection;
    }
    collection.setRights(rights);
    collection.setCachePolicy(keepForever());
    const QColor color(u'#' + board.color);
    if (color.isValid()) {
        collection.addAttribute(new Akonadi::CollectionColorAttribute(color));
    }
    return collection;
}

void NextcloudDeckResource::retrieveCollections()
{
    Client *api = client();
    if (!api) {
        return;
    }
    api->boards([this](const Error &error, const QList<Board> &boards) {
        if (error) {
            if (!handleTransientError(error)) {
                cancelTask(error.message);
            }
            return;
        }
        QList<Board> shown;
        QHash<QString, int> titles;
        for (const Board &board : boards) {
            // Deleted boards wait in Deck's trash; archived ones are put away.
            if (!board.deleted && !board.archived) {
                shown.append(board);
                ++titles[board.title];
            }
        }
        Akonadi::Collection::List collections{rootCollection()};
        for (const Board &board : std::as_const(shown)) {
            Akonadi::Collection collection = boardCollection(board);
            // Akonadi needs a distinct name for each board.
            if (titles.value(board.title) > 1) {
                collection.setName(i18nc("@title board, %1 is its title and %2 its number", "%1 (%2)", board.title, board.id));
            }
            collections.append(collection);
        }
        collectionsRetrieved(collections);
    });
}

void NextcloudDeckResource::retrieveItems(const Akonadi::Collection &collection)
{
    const qint64 boardId = boardIdOf(collection);
    if (boardId <= 0) {
        itemsRetrieved({});
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->stacks(boardId, [this, collection, boardId](const Error &error, const QList<Stack> &stacks) {
        if (error) {
            if (!handleTransientError(error)) {
                cancelTask(error.message);
            }
            return;
        }
        // What is stored here already, to store only the cards that changed.
        auto local = new Akonadi::ItemFetchJob(collection, this);
        local->fetchScope().setCacheOnly(true);
        local->fetchScope().fetchFullPayload(true);
        local->fetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::None);
        connect(local, &KJob::result, this, [this, local, stacks, boardId]() {
            if (local->error()) {
                cancelTask(local->errorString());
                return;
            }
            QHash<QString, Akonadi::Item> stored;
            const Akonadi::Item::List items = local->items();
            for (const Akonadi::Item &item : items) {
                // Tasks made here and not sent yet have no card.
                if (!item.remoteId().isEmpty()) {
                    stored.insert(item.remoteId(), item);
                }
            }
            const QString server = host();
            Akonadi::Item::List changed;
            QSet<QString> here;
            for (const Stack &stack : stacks) {
                for (const Card &card : stack.cards) {
                    const QString remoteId = QString::number(card.id);
                    const QString revision = CardRevision::of(boardId, card).toString();
                    here.insert(remoteId);
                    const auto found = stored.constFind(remoteId);
                    if (found != stored.cend() && found->remoteRevision() == revision) {
                        continue;
                    }
                    // A stored task keeps its UID and what Deck has no place for, such as its priority.
                    KCalendarCore::Todo::Ptr todo = found != stored.cend() ? todoOf(*found) : KCalendarCore::Todo::Ptr();
                    if (todo) {
                        applyCard(todo, card, stack);
                    } else {
                        todo = todoFromCard(card, stack, cardUid(server, card.id));
                    }
                    Akonadi::Item item(todoMimeType());
                    item.setRemoteId(remoteId);
                    item.setRemoteRevision(revision);
                    item.setPayloadFromData(toICal(todo));
                    changed.append(item);
                }
            }
            // Deleted, archived, or moved to another board.
            Akonadi::Item::List removed;
            for (auto it = stored.cbegin(); it != stored.cend(); ++it) {
                if (!here.contains(it.key())) {
                    Akonadi::Item gone(it->id());
                    gone.setRemoteId(it->remoteId());
                    removed.append(gone);
                }
            }
            itemsRetrievedIncremental(changed, removed);
        });
    });
}

bool NextcloudDeckResource::retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    // Cards are stored in full when they are synced; this brings one back if it was not.
    auto fetched = std::make_shared<Akonadi::Item::List>();
    inTurn(
        static_cast<int>(items.size()),
        0,
        [this, items, fetched](int index, const std::function<void()> &next) {
            Client *api = client();
            if (!api) {
                return;
            }
            const Akonadi::Item item = items.at(index);
            const qint64 boardId = CardRevision::fromString(item.remoteRevision()).boardId;
            api->stacks(boardId, [this, item, boardId, fetched, next](const Error &error, const QList<Stack> &stacks) {
                if (error) {
                    if (!handleTransientError(error)) {
                        cancelTask(error.message);
                    }
                    return;
                }
                for (const Stack &stack : stacks) {
                    for (const Card &card : stack.cards) {
                        if (QString::number(card.id) == item.remoteId()) {
                            Akonadi::Item filled = item;
                            filled.setRemoteRevision(CardRevision::of(boardId, card).toString());
                            filled.setPayloadFromData(toICal(todoFromCard(card, stack, cardUid(host(), card.id))));
                            fetched->append(filled);
                            next();
                            return;
                        }
                    }
                }
                cancelTask(i18nc("@info", "The card is not on the Nextcloud server any more."));
            });
        },
        [this, fetched]() {
            itemsRetrieved(*fetched);
        });
    return true;
}

void NextcloudDeckResource::createCard(qint64 boardId, const KCalendarCore::Todo::Ptr &todo, const CardDone &done)
{
    Client *api = client();
    if (!api) {
        return;
    }
    api->stacks(boardId, [this, boardId, todo, done](const Error &error, const QList<Stack> &stacks) {
        if (error) {
            done(error, {});
            return;
        }
        const auto createIn = [this, boardId, todo, done](qint64 stackId) {
            Client *api = client();
            if (!api) {
                return;
            }
            Card draft = cardFromTodo(todo, Card{});
            draft.stackId = stackId;
            api->createCard(boardId, stackId, draft, [this, boardId, todo, done](const Error &error, const Card &created) {
                if (error) {
                    done(error, {});
                    return;
                }
                // The done state, labels, and a "Done" stack need the card to exist.
                saveCard(boardId, created, todo, created.stackId, done);
            });
        };
        if (!stacks.isEmpty()) {
            createIn(targetStack(false, stacks, stackIdOf(todo), true));
            return;
        }
        // A card needs a stack; a new board has none.
        Client *api = client();
        if (!api) {
            return;
        }
        api->createStack(boardId,
                         i18nc("@item the first stack of a Nextcloud Deck board", "To do"),
                         0,
                         [createIn, done](const Error &error, const Stack &stack) {
                             if (error) {
                                 done(error, {});
                                 return;
                             }
                             createIn(stack.id);
                         });
    });
}

void NextcloudDeckResource::saveCard(qint64 boardId, const Card &current, const KCalendarCore::Todo::Ptr &todo, qint64 seenStackId, const CardDone &done)
{
    Client *api = client();
    if (!api) {
        return;
    }
    api->updateCard(boardId, cardFromTodo(todo, current), [this, boardId, current, todo, seenStackId, done](const Error &error, const Card &updated) {
        if (error) {
            done(error, {});
            return;
        }
        setLabels(boardId, current, todo->categories(), [this, boardId, current, updated, todo, seenStackId, done](const Error &error) {
            if (error) {
                done(error, {});
                return;
            }
            const auto finish = [this, boardId, current, done](qint64 stackId) {
                if (Client *api = client()) {
                    api->card(boardId, stackId, current.id, done);
                }
            };
            const bool hasDone = updated.hasDone || current.hasDone;
            // Moved to another stack here since the last sync.
            const qint64 wanted = stackIdOf(todo);
            const bool moved = wanted > 0 && wanted != seenStackId && wanted != current.stackId;
            if (!moved && hasDone) {
                finish(current.stackId);
                return;
            }
            Client *api = client();
            if (!api) {
                return;
            }
            api->stacks(boardId, [this, boardId, current, todo, moved, wanted, hasDone, finish, done](const Error &error, const QList<Stack> &stacks) {
                if (error) {
                    done(error, {});
                    return;
                }
                const qint64 target = targetStack(todo->isCompleted(), stacks, moved ? wanted : current.stackId, hasDone);
                if (target <= 0 || target == current.stackId) {
                    finish(current.stackId);
                    return;
                }
                Client *api = client();
                if (!api) {
                    return;
                }
                api->moveCard(boardId, current.stackId, current.id, target, current.order, [finish, target, done](const Error &error) {
                    if (error) {
                        done(error, {});
                        return;
                    }
                    finish(target);
                });
            });
        });
    });
}

void NextcloudDeckResource::setLabels(qint64 boardId, const Card &card, const QStringList &titles, const Client::Done &done)
{
    QStringList missing;
    for (const QString &title : titles) {
        const bool present = std::any_of(card.labels.cbegin(), card.labels.cend(), [&title](const Label &label) {
            return sameTitle(label.title, title);
        });
        const bool listed = std::any_of(missing.cbegin(), missing.cend(), [&title](const QString &other) {
            return sameTitle(other, title);
        });
        if (!present && !listed && !title.trimmed().isEmpty()) {
            missing.append(title.trimmed());
        }
    }
    QList<qint64> removing;
    for (const Label &label : card.labels) {
        const bool kept = std::any_of(titles.cbegin(), titles.cend(), [&label](const QString &title) {
            return sameTitle(label.title, title);
        });
        if (!kept) {
            removing.append(label.id);
        }
    }
    if (missing.isEmpty() && removing.isEmpty()) {
        done({});
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->board(boardId, [this, boardId, card, missing, removing, done](const Error &error, const Board &board) {
        if (error) {
            done(error);
            return;
        }
        auto assigning = std::make_shared<QList<qint64>>();
        QStringList creating;
        for (const QString &title : missing) {
            const auto label = std::find_if(board.labels.cbegin(), board.labels.cend(), [&title](const Label &each) {
                return sameTitle(each.title, title);
            });
            if (label != board.labels.cend()) {
                assigning->append(label->id);
            } else {
                creating.append(title);
            }
        }
        const auto change = [this, boardId, card, assigning, removing, done]() {
            // Assigning first, then removing, each in turn.
            const qsizetype assignCount = assigning->size();
            inTurn(
                static_cast<int>(assignCount + removing.size()),
                0,
                [this, boardId, card, assigning, removing, assignCount, done](int index, const std::function<void()> &next) {
                    Client *api = client();
                    if (!api) {
                        return;
                    }
                    const auto step = [next, done](const Error &error) {
                        if (error) {
                            done(error);
                            return;
                        }
                        next();
                    };
                    if (index < assignCount) {
                        api->assignLabel(boardId, card.stackId, card.id, assigning->at(index), step);
                    } else {
                        api->removeLabel(boardId, card.stackId, card.id, removing.at(index - assignCount), step);
                    }
                },
                [done]() {
                    done({});
                });
        };
        // Categories the board has no label for become labels.
        inTurn(
            static_cast<int>(creating.size()),
            0,
            [this, boardId, creating, assigning, done](int index, const std::function<void()> &next) {
                Client *api = client();
                if (!api) {
                    return;
                }
                api->createLabel(boardId, creating.at(index), labelColor, [assigning, next, done](const Error &error, const Label &label) {
                    if (error) {
                        done(error);
                        return;
                    }
                    assigning->append(label.id);
                    next();
                });
            },
            change);
    });
}

void NextcloudDeckResource::keepAsCopy(qint64 boardId, const KCalendarCore::Todo::Ptr &todo)
{
    KCalendarCore::Todo::Ptr copy(todo->clone());
    copy->setUid(KCalendarCore::CalFormat::createUniqueId());
    createCard(boardId, copy, [this](const Error &error, const Card &) {
        if (error) {
            Q_EMIT warning(i18nc("@info %1 is the server's message", "A changed task could not be kept as a copy on Nextcloud: %1", error.message));
        }
        // The copy, and the server's version of the original, come with the next sync.
        synchronize();
    });
}

void NextcloudDeckResource::commitCard(const Akonadi::Item &item, qint64 boardId, const Card &card)
{
    Akonadi::Item stored = item;
    stored.setRemoteId(QString::number(card.id));
    CardRevision revision = CardRevision::of(boardId, card);
    // The payload is still this one, without the card's stack; the next sync brings the server's.
    revision.etag = sentEtag;
    stored.setRemoteRevision(revision.toString());
    changeCommitted(stored);
}

void NextcloudDeckResource::itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection)
{
    const qint64 boardId = boardIdOf(collection);
    const KCalendarCore::Todo::Ptr todo = todoOf(item);
    if (!todo || boardId <= 0) {
        Q_EMIT warning(i18nc("@info", "Only tasks can be added to Nextcloud Deck, and only on a board."));
        changeProcessed();
        return;
    }
    createCard(boardId, todo, [this, item, boardId](const Error &error, const Card &card) {
        if (error) {
            changeFailed(error, i18nc("@info %1 is the server's message", "Nextcloud did not accept the new task: %1", error.message));
            return;
        }
        commitCard(item, boardId, card);
    });
}

void NextcloudDeckResource::itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    const KCalendarCore::Todo::Ptr todo = todoOf(item);
    if (!todo) {
        changeProcessed();
        return;
    }
    const CardRevision seen = CardRevision::fromString(item.remoteRevision());
    const qint64 cardId = item.remoteId().toLongLong();
    if (cardId <= 0 || seen.boardId <= 0) {
        // Never reached the server: send it as a new card.
        itemAdded(item, item.parentCollection());
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    // Deck does not check versions, so the card is read first.
    api->card(seen.boardId, seen.stackId, cardId, [this, item, todo, seen](const Error &error, const Card &current) {
        const auto committed = [this, item, seen](const Error &error, const Card &saved) {
            if (error) {
                changeFailed(error, i18nc("@info %1 is the server's message", "Nextcloud did not accept the task: %1", error.message));
                return;
            }
            commitCard(item, seen.boardId, saved);
        };
        if (error.kind == Error::Kind::NotFound) {
            // Deleted on the server while edited here: the edit makes it a new card.
            createCard(seen.boardId, todo, committed);
            return;
        }
        if (error) {
            changeFailed(error, i18nc("@info %1 is the server's message", "Nextcloud did not accept the task: %1", error.message));
            return;
        }
        if (current.lastModified != seen.lastModified) {
            // Changed on the server meanwhile: keep this version beside it.
            Q_EMIT warning(i18nc("@info", "A task was changed on Nextcloud while it was edited here, so this version is kept as a separate card."));
            changeProcessed();
            keepAsCopy(seen.boardId, todo);
            return;
        }
        saveCard(seen.boardId, current, todo, seen.stackId, committed);
    });
}

void NextcloudDeckResource::itemRemoved(const Akonadi::Item &item)
{
    const CardRevision seen = CardRevision::fromString(item.remoteRevision());
    const qint64 cardId = item.remoteId().toLongLong();
    if (cardId <= 0 || seen.boardId <= 0) {
        changeProcessed();
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->deleteCard(seen.boardId, seen.stackId, cardId, [this](const Error &error) {
        if (error && error.kind != Error::Kind::NotFound) {
            if (handleTransientError(error)) {
                return;
            }
            Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not delete the task: %1", error.message));
        }
        changeProcessed();
    });
}

void NextcloudDeckResource::itemMoved(const Akonadi::Item &item, const Akonadi::Collection &source, const Akonadi::Collection &destination)
{
    Q_UNUSED(source)
    const CardRevision seen = CardRevision::fromString(item.remoteRevision());
    const qint64 cardId = item.remoteId().toLongLong();
    const qint64 boardId = boardIdOf(destination);
    if (cardId <= 0 || seen.boardId <= 0) {
        itemAdded(item, destination);
        return;
    }
    const KCalendarCore::Todo::Ptr todo = todoOf(item);
    if (!todo || boardId <= 0) {
        Q_EMIT warning(i18nc("@info", "Only tasks can be added to Nextcloud Deck, and only on a board."));
        changeProcessed();
        return;
    }
    if (boardId == seen.boardId) {
        changeProcessed();
        return;
    }
    // A card moves to another board as a new card there; the stack is the new board's first.
    todo->removeCustomProperty(propertyApp, stackIdKey);
    createCard(boardId, todo, [this, item, seen, cardId, boardId](const Error &error, const Card &card) {
        if (error) {
            changeFailed(error, i18nc("@info %1 is the server's message", "Nextcloud did not accept the moved task: %1", error.message));
            return;
        }
        Client *api = client();
        if (!api) {
            return;
        }
        api->deleteCard(seen.boardId, seen.stackId, cardId, [this, item, boardId, card](const Error &error) {
            if (error && error.kind != Error::Kind::NotFound) {
                Q_EMIT warning(i18nc("@info %1 is the server's message", "The moved task is also still on its old board: %1", error.message));
            }
            commitCard(item, boardId, card);
        });
    });
}

void NextcloudDeckResource::collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent)
{
    if (parent.remoteId() != rootRemoteId) {
        Q_EMIT warning(i18nc("@info", "Nextcloud Deck boards cannot hold other boards."));
        changeProcessed();
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->createBoard(collection.name(), boardColor, [this, collection](const Error &error, const Board &board) {
        if (error) {
            changeFailed(error, i18nc("@info %1 is the server's message", "Nextcloud did not create the board: %1", error.message));
            return;
        }
        Akonadi::Collection added = collection;
        added.setRemoteId(QString::number(board.id));
        added.setRemoteRevision(board.etag);
        changeCommitted(added);
    });
}

void NextcloudDeckResource::collectionChanged(const Akonadi::Collection &collection)
{
    const qint64 boardId = boardIdOf(collection);
    if (boardId <= 0) {
        changeProcessed();
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    api->board(boardId, [this, collection, boardId](const Error &error, const Board &board) {
        if (error) {
            changeFailed(error, i18nc("@info %1 is the server's message", "Nextcloud did not rename the board: %1", error.message));
            return;
        }
        Board changed = board;
        // A name made distinct with the board's number keeps the title.
        QString title = collection.name();
        const QString numbered = u" (%1)"_s.arg(boardId);
        if (title.endsWith(numbered)) {
            title.chop(numbered.size());
        }
        changed.title = title;
        if (const auto color = collection.attribute<Akonadi::CollectionColorAttribute>(); color && color->color().isValid()) {
            changed.color = color->color().name().mid(1);
        }
        if (changed.title == board.title && changed.color.compare(board.color, Qt::CaseInsensitive) == 0) {
            changeCommitted(collection);
            return;
        }
        Client *api = client();
        if (!api) {
            return;
        }
        api->updateBoard(changed, [this, collection](const Error &error, const Board &saved) {
            if (error) {
                changeFailed(error, i18nc("@info %1 is the server's message", "Nextcloud did not rename the board: %1", error.message));
                return;
            }
            Akonadi::Collection renamed = collection;
            renamed.setRemoteRevision(saved.etag);
            changeCommitted(renamed);
        });
    });
}

void NextcloudDeckResource::collectionRemoved(const Akonadi::Collection &collection)
{
    const qint64 boardId = boardIdOf(collection);
    if (boardId <= 0) {
        changeProcessed();
        return;
    }
    Client *api = client();
    if (!api) {
        return;
    }
    // Deck keeps a deleted board in its trash for a while.
    api->deleteBoard(boardId, [this](const Error &error) {
        if (error && error.kind != Error::Kind::NotFound) {
            if (handleTransientError(error)) {
                return;
            }
            Q_EMIT warning(i18nc("@info %1 is the server's message", "Nextcloud did not delete the board: %1", error.message));
        }
        changeProcessed();
    });
}
} // namespace OpusMC::NextcloudDeck

AKONADI_RESOURCE_CORE_MAIN(OpusMC::NextcloudDeck::NextcloudDeckResource)

#include "moc_nextclouddeckresource.cpp"
