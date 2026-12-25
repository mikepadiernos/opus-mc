/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "markdownnotesresource.h"
#include "markdownnotesresource_debug.h"
#include "notefiles.h"

#include <Akonadi/CachePolicy>
#include <Akonadi/ChangeRecorder>
#include <Akonadi/ItemFetchScope>

#include <KConfigGroup>
#include <KDirWatch>
#include <KLocalizedString>

#include <QDBusConnection>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

#include <functional>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Notes
{
namespace
{
Akonadi::CachePolicy keepForever()
{
    // Notes are small and always wanted offline.
    Akonadi::CachePolicy policy;
    policy.setInheritFromParent(false);
    policy.setCacheTimeout(-1);
    policy.setIntervalCheckTime(-1);
    policy.setSyncOnDemand(false);
    policy.setLocalParts({u"RFC822"_s});
    return policy;
}

QString defaultVault()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + u"/Notes"_s;
}

QStringList namesIn(const QString &dir)
{
    return QDir(dir).entryList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
}

bool writeFile(const QString &path, const QByteArray &content)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(content);
    return file.commit();
}
}

MarkdownNotesResource::MarkdownNotesResource(const QString &id)
    : ResourceBase(id)
{
    mVault = KConfigGroup(config(), u"General"_s).readEntry("Path", defaultVault());
    QDir().mkpath(mVault);
    changeRecorder()->itemFetchScope().fetchFullPayload(true);
    changeRecorder()->fetchCollection(true);
    QDBusConnection::sessionBus().registerObject(u"/MarkdownNotes"_s, this, QDBusConnection::ExportScriptableSlots);

    // Other programs may change the folder at any time; follow them a moment later.
    mSyncTimer.setSingleShot(true);
    mSyncTimer.setInterval(1500);
    connect(&mSyncTimer, &QTimer::timeout, this, [this]() {
        synchronize();
    });
    watchVault();
    QTimer::singleShot(0, this, [this]() {
        synchronize();
    });
}

MarkdownNotesResource::~MarkdownNotesResource() = default;

void MarkdownNotesResource::setVaultPath(const QString &path)
{
    const QString cleaned = QDir::cleanPath(path);
    if (cleaned.isEmpty() || cleaned == mVault) {
        return;
    }
    if (!QDir().mkpath(cleaned)) {
        Q_EMIT warning(i18nc("@info %1 is a folder", "The notes folder %1 cannot be created.", cleaned));
        return;
    }
    mVault = cleaned;
    KConfigGroup general(config(), u"General"_s);
    general.writeEntry("Path", mVault);
    config()->sync();
    watchVault();
    synchronize();
    // A sync already running still reads the old folder; follow it with another.
    scheduleSync();
}

QString MarkdownNotesResource::vaultPath() const
{
    return mVault;
}

void MarkdownNotesResource::watchVault()
{
    delete mWatch;
    mWatch = new KDirWatch(this);
    mWatch->addDir(mVault, KDirWatch::WatchFiles | KDirWatch::WatchSubDirs);
    connect(mWatch, &KDirWatch::dirty, this, &MarkdownNotesResource::scheduleSync);
    connect(mWatch, &KDirWatch::created, this, &MarkdownNotesResource::scheduleSync);
    connect(mWatch, &KDirWatch::deleted, this, &MarkdownNotesResource::scheduleSync);
}

void MarkdownNotesResource::scheduleSync()
{
    mSyncTimer.start();
}

QString MarkdownNotesResource::pathOf(const QString &remoteId) const
{
    if (remoteId.isEmpty() || remoteId == rootRemoteId) {
        return mVault;
    }
    return mVault + u'/' + remoteId;
}

QString MarkdownNotesResource::relativeOf(const QString &path) const
{
    return QDir(mVault).relativeFilePath(path);
}

Akonadi::Collection MarkdownNotesResource::collectionFor(const QString &relativeDir, const Akonadi::Collection &parent) const
{
    Akonadi::Collection collection;
    collection.setParentCollection(parent);
    collection.setRemoteId(relativeDir.isEmpty() ? QString(rootRemoteId) : relativeDir);
    collection.setName(relativeDir.isEmpty() ? QFileInfo(mVault).fileName() : relativeDir.section(u'/', -1));
    collection.setContentMimeTypes({Akonadi::Collection::mimeType(), QString(noteMimeType)});
    Akonadi::Collection::Rights rights =
        Akonadi::Collection::CanCreateItem | Akonadi::Collection::CanChangeItem | Akonadi::Collection::CanDeleteItem | Akonadi::Collection::CanCreateCollection;
    if (!relativeDir.isEmpty()) {
        rights |= Akonadi::Collection::CanChangeCollection | Akonadi::Collection::CanDeleteCollection;
    }
    collection.setRights(rights);
    collection.setCachePolicy(keepForever());
    return collection;
}

Akonadi::Item MarkdownNotesResource::itemFor(const QString &path) const
{
    Akonadi::Item item{QString(noteMimeType)};
    item.setRemoteId(relativeOf(path));
    item.setRemoteRevision(revisionOf(QFileInfo(path)));
    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        item.setPayloadFromData(file.readAll());
    }
    return item;
}

void MarkdownNotesResource::retrieveCollections()
{
    if (!QDir(mVault).exists() && !QDir().mkpath(mVault)) {
        cancelTask(i18nc("@info %1 is a folder", "The notes folder %1 cannot be created.", mVault));
        return;
    }
    Akonadi::Collection::List collections;
    const Akonadi::Collection root = collectionFor(QString(), Akonadi::Collection::root());
    collections.append(root);
    const std::function<void(const QString &, const Akonadi::Collection &)> walk = [&](const QString &dir, const Akonadi::Collection &parent) {
        const QStringList folders = QDir(dir).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QString &name : folders) {
            if (!isNoteFolder(name)) {
                continue;
            }
            const QString path = dir + u'/' + name;
            Akonadi::Collection folder = collectionFor(relativeOf(path), parent);
            collections.append(folder);
            Akonadi::Collection reference;
            reference.setRemoteId(folder.remoteId());
            walk(path, reference);
        }
    };
    Akonadi::Collection rootReference;
    rootReference.setRemoteId(root.remoteId());
    walk(mVault, rootReference);
    collectionsRetrieved(collections);
}

void MarkdownNotesResource::retrieveItems(const Akonadi::Collection &collection)
{
    const QString dir = pathOf(collection.remoteId());
    Akonadi::Item::List items;
    const QStringList files = QDir(dir).entryList(QDir::Files, QDir::Name);
    for (const QString &name : files) {
        if (isNoteFile(name)) {
            items.append(itemFor(dir + u'/' + name));
        }
    }
    // The whole folder: notes whose files are gone are removed here too.
    itemsRetrieved(items);
}

bool MarkdownNotesResource::retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    Akonadi::Item::List found;
    for (const Akonadi::Item &item : items) {
        Akonadi::Item read = itemFor(pathOf(item.remoteId()));
        read.setId(item.id());
        found.append(read);
    }
    itemsRetrieved(found);
    return true;
}

void MarkdownNotesResource::itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection)
{
    const QString dir = pathOf(collection.remoteId());
    const QByteArray content = item.hasPayload() ? item.payloadData() : QByteArray();
    const QString path = dir + u'/' + fileNameFor(content, namesIn(dir));
    if (!writeFile(path, content)) {
        cancelTask(i18nc("@info %1 is a file", "The note could not be saved as %1.", path));
        return;
    }
    Akonadi::Item added(item);
    added.setRemoteId(relativeOf(path));
    added.setRemoteRevision(revisionOf(QFileInfo(path)));
    changeCommitted(added);
}

void MarkdownNotesResource::itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts)
{
    Q_UNUSED(parts)
    if (!item.hasPayload()) {
        changeProcessed();
        return;
    }
    const QString path = pathOf(item.remoteId());
    const QFileInfo info(path);
    const QString onDisk = revisionOf(info);
    if (info.exists() && !item.remoteRevision().isEmpty() && onDisk != item.remoteRevision()) {
        // Changed here and by another program: keep both, never write over the other.
        const QString dir = info.absolutePath();
        const QString copy = dir + u'/' + conflictCopyName(info.fileName(), namesIn(dir));
        if (!writeFile(copy, item.payloadData())) {
            cancelTask(i18nc("@info %1 is a file", "The note could not be saved as %1.", copy));
            return;
        }
        Q_EMIT warning(i18nc("@info %1 is a note, %2 its copy",
                             "%1 was changed by another program; the version from here was saved as %2.",
                             info.fileName(),
                             QFileInfo(copy).fileName()));
        Akonadi::Item stale(item);
        // An empty revision makes the next sync read the file again.
        stale.setRemoteRevision(QString());
        changeCommitted(stale);
        synchronize();
        return;
    }
    QDir().mkpath(info.absolutePath());
    if (!writeFile(path, item.payloadData())) {
        cancelTask(i18nc("@info %1 is a file", "The note could not be saved as %1.", path));
        return;
    }
    Akonadi::Item saved(item);
    saved.setRemoteRevision(revisionOf(QFileInfo(path)));
    changeCommitted(saved);
}

void MarkdownNotesResource::itemRemoved(const Akonadi::Item &item)
{
    if (!moveToTrash(pathOf(item.remoteId()), mVault)) {
        Q_EMIT warning(i18nc("@info %1 is a file", "%1 could not be moved to the trash.", item.remoteId()));
    }
    changeProcessed();
}

void MarkdownNotesResource::collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent)
{
    const QString parentDir = pathOf(parent.remoteId());
    const QString path = parentDir + u'/' + folderNameFor(collection.name(), namesIn(parentDir));
    if (!QDir().mkpath(path)) {
        cancelTask(i18nc("@info %1 is a folder", "The folder %1 could not be created.", path));
        return;
    }
    Akonadi::Collection added(collection);
    added.setRemoteId(relativeOf(path));
    added.setName(QFileInfo(path).fileName());
    added.setContentMimeTypes({Akonadi::Collection::mimeType(), QString(noteMimeType)});
    changeCommitted(added);
}

void MarkdownNotesResource::collectionChanged(const Akonadi::Collection &collection)
{
    const QString path = pathOf(collection.remoteId());
    if (collection.remoteId() == rootRemoteId || QFileInfo(path).fileName() == collection.name()) {
        changeCommitted(collection);
        return;
    }
    const QString parentDir = QFileInfo(path).absolutePath();
    const QString renamed = parentDir + u'/' + folderNameFor(collection.name(), namesIn(parentDir));
    if (!QDir().rename(path, renamed)) {
        cancelTask(i18nc("@info %1 is a folder", "The folder %1 could not be renamed.", path));
        return;
    }
    Akonadi::Collection changed(collection);
    changed.setRemoteId(relativeOf(renamed));
    changed.setName(QFileInfo(renamed).fileName());
    changeCommitted(changed);
    // Its notes now live under the new path.
    synchronize();
}

void MarkdownNotesResource::collectionRemoved(const Akonadi::Collection &collection)
{
    if (collection.remoteId() != rootRemoteId && !moveToTrash(pathOf(collection.remoteId()), mVault)) {
        Q_EMIT warning(i18nc("@info %1 is a folder", "%1 could not be moved to the trash.", collection.remoteId()));
    }
    changeProcessed();
}
}

// Newer Akonadi names the main function of a resource without widgets this way.
#ifdef AKONADI_RESOURCE_CORE_MAIN
AKONADI_RESOURCE_CORE_MAIN(OpusMC::Notes::MarkdownNotesResource)
#else
AKONADI_RESOURCE_MAIN(OpusMC::Notes::MarkdownNotesResource)
#endif

#include "moc_markdownnotesresource.cpp"
