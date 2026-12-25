/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/ResourceBase>

#include <QTimer>

class KDirWatch;

namespace OpusMC::Notes
{
/**
 * Akonadi resource for a folder of Markdown notes (#305).
 *
 * The folder is the root collection, its subfolders are collections below it,
 * and each .md file is an item with the file's bytes as its payload. Remote
 * ids are paths relative to the folder, and remote revisions the files'
 * modification time and size. Hidden files and folders are left alone.
 *
 * Everything is local, so it works offline. Edits made by other programs are
 * picked up while it runs and on start. A note changed here while its file
 * changed on disk is never written over: this version is saved next to it as
 * a conflict copy, and both appear. Deleted notes and folders go to the trash.
 *
 * The folder is the Path entry of the General settings group, by default
 * Notes in the documents folder. setVaultPath() on the
 * org.kde.opusmc.MarkdownNotes D-Bus interface at /MarkdownNotes changes it.
 */
class MarkdownNotesResource : public Akonadi::ResourceBase, public Akonadi::AgentBase::ObserverV2
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.opusmc.MarkdownNotes")
public:
    explicit MarkdownNotesResource(const QString &id);
    ~MarkdownNotesResource() override;

    /** Remote id of the root collection: the folder itself. */
    static constexpr QLatin1StringView rootRemoteId{"/"};

public Q_SLOTS:
    /** Uses the notes in @p path, creating the folder when it is missing, and syncs. */
    Q_SCRIPTABLE void setVaultPath(const QString &path);
    Q_SCRIPTABLE QString vaultPath() const;

protected:
    void retrieveCollections() override;
    void retrieveItems(const Akonadi::Collection &collection) override;
    bool retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts) override;

    void itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection) override;
    void itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts) override;
    void itemRemoved(const Akonadi::Item &item) override;
    void collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent) override;
    void collectionChanged(const Akonadi::Collection &collection) override;
    void collectionRemoved(const Akonadi::Collection &collection) override;

private:
    /** The absolute path of the file or folder with remote id @p remoteId. */
    [[nodiscard]] QString pathOf(const QString &remoteId) const;
    [[nodiscard]] QString relativeOf(const QString &path) const;
    [[nodiscard]] Akonadi::Collection collectionFor(const QString &relativeDir, const Akonadi::Collection &parent) const;
    [[nodiscard]] Akonadi::Item itemFor(const QString &path) const;
    void watchVault();
    void scheduleSync();

    QString mVault;
    KDirWatch *mWatch = nullptr;
    QTimer mSyncTimer;
};
}
