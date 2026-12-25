/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "nextcloudnotesclient.h"

#include <Akonadi/ResourceBase>

#include <QDateTime>
#include <QHash>

#include <memory>

namespace OpusMC::NextcloudNotes
{
/**
 * Akonadi resource for a Nextcloud Notes account (#455), so its notes show in
 * the Notes workspace beside Local Notes and stay usable offline.
 *
 * The account is the root collection and each category a collection below
 * it, nested at its "/". Notes are text/markdown items, as in the Markdown
 * notes resource: the payload is the note's Markdown, and the remote id is a
 * path below the notes folder, such as "Home/Errands/Groceries.md", so titles
 * and links work the same way. A note keeps its remote id when it is renamed,
 * so it is not replaced while being edited; its remote revision is the
 * server's id and ETag as "id:etag".
 *
 * Every note is downloaded, so the notes stay readable offline, and only
 * notes whose ETag changed are downloaded again. Changes made offline are
 * recorded and sent in order when the connection returns. A change is sent
 * with the ETag it was based on; when the note changed on the server
 * meanwhile, this version is saved as a separate note and the server's
 * version comes back, so nothing is overwritten. A category exists on the
 * server only while it holds a note, so empty categories made here are
 * remembered until they get one.
 *
 * The account is set with configureAccount() on the
 * org.kde.opusmc.NextcloudNotes D-Bus interface at /NextcloudNotes; the app
 * password is kept in the system keychain.
 */
class NextcloudNotesResource : public Akonadi::ResourceBase, public Akonadi::AgentBase::ObserverV2
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.opusmc.NextcloudNotes")

public:
    explicit NextcloudNotesResource(const QString &id);
    ~NextcloudNotesResource() override;

    /** Remote id of the root collection: the notes folder itself. */
    static constexpr QLatin1StringView rootRemoteId{"/"};
    static constexpr QLatin1StringView keychainService{"opus-mc-nextcloud-notes"};

    /** The category a collection with @p remoteId stands for; empty for the root. */
    [[nodiscard]] static QString categoryOf(const QString &collectionRemoteId);
    /** The remote id for a note titled @p title in @p category, not among @p taken. */
    [[nodiscard]] static QString notePath(const QString &category, const QString &title, qint64 id, const QSet<QString> &taken);
    /** The server id in a note's remote revision, or 0. */
    [[nodiscard]] static qint64 idOf(const QString &remoteRevision);
    /** The ETag in a note's remote revision. */
    [[nodiscard]] static QString etagOf(const QString &remoteRevision);
    [[nodiscard]] static QString revision(const Note &note);

public Q_SLOTS:
    /**
     * Uses the Nextcloud account at @p server as @p user. A non-empty
     * @p appPassword replaces the stored one. Then syncs.
     */
    Q_SCRIPTABLE void configureAccount(const QString &server, const QString &user, const QString &appPassword);

protected:
    void retrieveCollections() override;
    void retrieveItems(const Akonadi::Collection &collection) override;
    bool retrieveItems(const Akonadi::Item::List &items, const QSet<QByteArray> &parts) override;

    void itemAdded(const Akonadi::Item &item, const Akonadi::Collection &collection) override;
    void itemChanged(const Akonadi::Item &item, const QSet<QByteArray> &parts) override;
    void itemRemoved(const Akonadi::Item &item) override;
    void itemMoved(const Akonadi::Item &item, const Akonadi::Collection &source, const Akonadi::Collection &destination) override;
    void collectionAdded(const Akonadi::Collection &collection, const Akonadi::Collection &parent) override;
    void collectionChanged(const Akonadi::Collection &collection) override;
    void collectionRemoved(const Akonadi::Collection &collection) override;

private:
    void loadPassword();
    /** The client for the configured account, or nullptr after cancelling the task. */
    Client *client();
    /**
     * Handles an error that may pass: waits offline and retries, or marks the
     * account broken until the user fixes it. @return false for other errors.
     */
    bool handleTransientError(const Error &error);
    /** Lists every note without content, at most once per sync burst. */
    void listNotes(const std::function<void(const Error &, const QList<Note> &)> &done);
    /** Every note with content, at most once per sync burst. */
    void listNotesWithContent(const std::function<void(const Error &, const QList<Note> &)> &done);
    void forgetListing();
    [[nodiscard]] Akonadi::Collection rootCollection();
    [[nodiscard]] Akonadi::Collection categoryCollection(const QString &category) const;
    /** Empty categories made here, which the server does not list. */
    [[nodiscard]] QStringList localCategories();
    void setLocalCategories(const QStringList &categories);
    /** Saves @p content as a separate note in @p category, so a change the server refused is kept. */
    void keepAsCopy(const QString &content, const QString &category);
    /** Changes the category of every note in @p from, or below it, to the same place in @p to. */
    void moveCategory(const QString &from, const QString &to, const std::function<void(const Error &)> &done);

    std::unique_ptr<Client> mClient;
    QString mPassword;
    bool mPasswordLoaded = false;
    QList<Note> mListing;
    QList<Note> mFullListing;
    QDateTime mListedAt;
    QDateTime mFullListedAt;
};
} // namespace OpusMC::NextcloudNotes
