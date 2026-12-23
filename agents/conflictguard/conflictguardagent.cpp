/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "conflictguardagent.h"
#include "conflictcopy.h"
#include "conflictguardagent_debug.h"

#include <Akonadi/ChangeRecorder>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemCreateJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>

#include <KLocalizedString>
#include <KNotification>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

using namespace Qt::Literals::StringLiterals;

namespace
{
/** The resource that settles conflicts by dropping the local change; see the class documentation. */
constexpr QLatin1StringView davResource("akonadi_davgroupware_resource");

/** How many conflicts the file keeps for the Accounts window. */
constexpr qsizetype keptConflicts = 100;

bool isGuarded(const Akonadi::Collection &collection)
{
    return collection.resource().startsWith(davResource);
}

const QStringList &guardedMimeTypes()
{
    static const QStringList types = {
        u"application/x-vnd.akonadi.calendar.event"_s,
        u"application/x-vnd.akonadi.calendar.todo"_s,
        u"application/x-vnd.akonadi.calendar.journal"_s,
        u"text/directory"_s,
    };
    return types;
}
}

ConflictGuardAgent::ConflictGuardAgent(const QString &id)
    : Akonadi::AgentBase(id)
{
    load();
    for (const QString &type : guardedMimeTypes()) {
        changeRecorder()->setMimeTypeMonitored(type);
    }
    changeRecorder()->itemFetchScope().fetchFullPayload(true);
    changeRecorder()->itemFetchScope().setCacheOnly(true);
    changeRecorder()->itemFetchScope().setFetchModificationTime(false);
    // Each change is followed as it happens; changes that wait to be sent are saved instead.
    changeRecorder()->setChangeRecordingEnabled(false);
    seed();
}

ConflictGuardAgent::~ConflictGuardAgent() = default;

void ConflictGuardAgent::itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection)
{
    enqueue(Event{false, item, collection.isValid() ? collection.id() : item.parentCollection().id()});
    changeProcessed();
}

void ConflictGuardAgent::itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &partIdentifiers)
{
    Q_UNUSED(partIdentifiers)
    enqueue(Event{false, item, item.parentCollection().id()});
    changeProcessed();
}

void ConflictGuardAgent::itemRemoved(const Akonadi::Item &item)
{
    enqueue(Event{true, item, item.parentCollection().id()});
    changeProcessed();
}

void ConflictGuardAgent::seed()
{
    auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
    job->fetchScope().setContentMimeTypes(guardedMimeTypes());
    connect(job, &KJob::result, this, [this, job] {
        if (job->error()) {
            qCWarning(CONFLICTGUARDAGENT_LOG) << "Cannot list the collections:" << job->errorString();
            seedFinished();
            return;
        }
        seedItems(job->collections());
    });
}

void ConflictGuardAgent::seedItems(const Akonadi::Collection::List &collections)
{
    for (const Akonadi::Collection &collection : collections) {
        if (!isGuarded(collection)) {
            mIgnored.insert(collection.id());
            continue;
        }
        mGuarded.insert(collection.id(), collection.resource());
        auto job = new Akonadi::ItemFetchJob(collection, this);
        job->fetchScope().setCacheOnly(true);
        job->fetchScope().setFetchModificationTime(false);
        ++mSeedJobs;
        connect(job, &KJob::result, this, [this, job] {
            Akonadi::Item::List settled;
            if (!job->error()) {
                const Akonadi::Item::List items = job->items();
                for (const Akonadi::Item &item : items) {
                    if (mTracker.know(item.id(), item.remoteRevision())) {
                        settled.append(item);
                    }
                }
            }
            if (settled.isEmpty()) {
                seedFinished();
                return;
            }
            // Changes that waited across a restart and were sent meanwhile: their content tells how it went.
            auto content = new Akonadi::ItemFetchJob(settled, this);
            content->fetchScope().fetchFullPayload(true);
            content->fetchScope().setCacheOnly(true);
            connect(content, &KJob::result, this, [this, content] {
                if (!content->error()) {
                    const Akonadi::Item::List items = content->items();
                    for (const Akonadi::Item &item : items) {
                        apply(Event{false, item, item.parentCollection().id()});
                    }
                }
                seedFinished();
            });
        });
    }
    if (mSeedJobs == 0) {
        ++mSeedJobs;
        seedFinished();
    }
}

void ConflictGuardAgent::seedFinished()
{
    if (mSeedJobs > 0) {
        --mSeedJobs;
    }
    if (mSeedJobs == 0 && !mSeeded) {
        mSeeded = true;
        save();
        processQueue();
    }
}

void ConflictGuardAgent::enqueue(const Event &event)
{
    mQueue.enqueue(event);
    processQueue();
}

void ConflictGuardAgent::processQueue()
{
    // Changes are applied in order, after the items are known, so a change is never compared with a later one.
    while (mSeeded && !mClassifying && !mQueue.isEmpty()) {
        const Event &next = mQueue.head();
        if (!next.removed && next.collection >= 0 && !mGuarded.contains(next.collection) && !mIgnored.contains(next.collection)) {
            classify(next.collection);
            return;
        }
        const Event event = mQueue.dequeue();
        if (event.removed || mGuarded.contains(event.collection)) {
            apply(event);
        }
    }
}

void ConflictGuardAgent::classify(Akonadi::Collection::Id collection)
{
    mClassifying = true;
    auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection(collection), Akonadi::CollectionFetchJob::Base, this);
    connect(job, &KJob::result, this, [this, job, collection] {
        const Akonadi::Collection::List found = job->error() ? Akonadi::Collection::List() : job->collections();
        if (!found.isEmpty() && isGuarded(found.constFirst())) {
            mGuarded.insert(collection, found.constFirst().resource());
        } else {
            mIgnored.insert(collection);
        }
        mClassifying = false;
        processQueue();
    });
}

void ConflictGuardAgent::apply(const Event &event)
{
    const qint64 id = event.item.id();
    const bool waited = mTracker.isPending(id);
    if (event.removed) {
        mTracker.removed(id);
    } else {
        if (!event.item.hasPayload()) {
            return;
        }
        const QByteArray content = event.item.payloadData();
        if (content.isEmpty()) {
            return;
        }
        if (const std::optional<QByteArray> lost = mTracker.changed(id, content, event.item.remoteRevision(), QDateTime::currentDateTimeUtc())) {
            keepCopy(event.item, *lost);
        }
    }
    if (waited || mTracker.isPending(id)) {
        save();
    }
}

void ConflictGuardAgent::keepCopy(const Akonadi::Item &item, const QByteArray &lost)
{
    const QString title = OpusMC::ConflictGuard::conflictTitle(lost);
    const QString account = mGuarded.value(item.parentCollection().id());
    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QByteArray copyData = OpusMC::ConflictGuard::conflictCopy(lost,
                                                                    i18nc("@item added to the title of a copy kept after a sync conflict", " (conflict copy)"),
                                                                    u"-conflict-"_s + now.toString(u"yyyyMMddTHHmmss"_s));
    if (copyData.isEmpty()) {
        qCWarning(CONFLICTGUARDAGENT_LOG) << "Cannot copy item" << item.id() << "of type" << item.mimeType();
        report(account, title, false);
        return;
    }
    Akonadi::Item copy(item.mimeType());
    copy.setPayloadFromData(copyData);
    auto job = new Akonadi::ItemCreateJob(copy, Akonadi::Collection(item.parentCollection().id()), this);
    connect(job, &KJob::result, this, [this, job, account, title, id = item.id()] {
        if (job->error()) {
            qCWarning(CONFLICTGUARDAGENT_LOG) << "Cannot store the copy of item" << id << ":" << job->errorString();
        }
        report(account, title, !job->error());
    });
}

void ConflictGuardAgent::report(const QString &account, const QString &title, bool copied)
{
    mConflicts.append(QJsonObject{
        {u"account"_s, account},
        {u"title"_s, title},
        {u"time"_s, QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
        {u"kept"_s, copied},
    });
    while (mConflicts.size() > keptConflicts) {
        mConflicts.removeFirst();
    }
    save();

    const QString name = title.isEmpty() ? i18nc("@info an item without a title", "An item") : i18nc("@info a quoted item title", "“%1”", title);
    const QString text = copied ? i18nc("@info",
                                        "%1 was changed here and on the server. The server's version is shown, and your version was kept "
                                        "as a copy next to it.",
                                        name)
                                : i18nc("@info", "%1 was changed here and on the server. The server's version is shown; your version could not be kept.", name);
    Q_EMIT warning(text);
    auto notification = new KNotification(u"conflictcopy"_s, KNotification::CloseOnTimeout);
    notification->setComponentName(u"akonadi_opusmc_conflictguard_agent"_s);
    notification->setTitle(i18nc("@title", "Sync conflict"));
    notification->setText(text);
    notification->setIconName(u"document-save-as"_s);
    notification->sendEvent();
}

QString ConflictGuardAgent::storePath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/opus-mc/conflictguard/"_s + identifier() + u".json"_s;
}

void ConflictGuardAgent::load()
{
    QFile file(storePath());
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonObject saved = QJsonDocument::fromJson(file.readAll()).object();
        mTracker.restore(saved.value(u"pending"_s).toObject());
        mConflicts = saved.value(u"conflicts"_s).toArray();
    }
}

void ConflictGuardAgent::save() const
{
    const QString path = storePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qCWarning(CONFLICTGUARDAGENT_LOG) << "Cannot save the changes waiting to be sent:" << file.errorString();
        return;
    }
    const QJsonObject saved{{u"pending"_s, mTracker.toJson()}, {u"conflicts"_s, mConflicts}};
    file.write(QJsonDocument(saved).toJson(QJsonDocument::Compact));
    if (!file.commit()) {
        qCWarning(CONFLICTGUARDAGENT_LOG) << "Cannot save the changes waiting to be sent:" << file.errorString();
    }
}

// Newer Akonadi names the main function of an agent without widgets this way.
#ifdef AKONADI_AGENT_CORE_MAIN
AKONADI_AGENT_CORE_MAIN(ConflictGuardAgent)
#else
AKONADI_AGENT_MAIN(ConflictGuardAgent)
#endif

#include "moc_conflictguardagent.cpp"
