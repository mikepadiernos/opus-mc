/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "nextcloudnewsclient.h"

#include <Akonadi/ResourceBase>

#include <memory>

namespace OpusMC::NextcloudNews
{
/**
 * Akonadi resource for one Nextcloud News account, following the News source
 * contract in docs/development/news-sources.md.
 *
 * It is offline first. Every folder, feed, and article is kept locally with no
 * expiry; the first update downloads every article, and later ones fetch only
 * what changed. The resource declares that it needs the network, so Akonadi
 * takes it offline without a connection. Changes made meanwhile (read,
 * starred, new feeds and folders, renames, moves, and deletions) apply locally
 * at once, are recorded by Akonadi, and are sent in order once the resource is
 * online again. A change that fails because the server cannot be reached is
 * kept and retried; one the server refuses is undone and reported.
 *
 * The server address and user name are in the General group of the resource
 * settings; the app password is in the system keychain, never in settings.
 * The Accounts window sets an account through the org.kde.opusmc.NextcloudNews
 * D-Bus interface at /NextcloudNews.
 */
class NextcloudNewsResource : public Akonadi::ResourceBase, public Akonadi::AgentBase::ObserverV2
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.opusmc.NextcloudNews")
public:
    explicit NextcloudNewsResource(const QString &id);
    ~NextcloudNewsResource() override;

    /** Remote id of the account's root collection. */
    static constexpr QLatin1StringView rootRemoteId{"nextcloud-news"};
    static constexpr QLatin1StringView folderPrefix{"folder:"};
    static constexpr QLatin1StringView feedPrefix{"feed:"};
    /** Keychain service under which app passwords are stored, keyed by resource id. */
    static constexpr QLatin1StringView keychainService{"opus-mc-nextcloud-news"};

public Q_SLOTS:
    /**
     * Sets the account: the server address and user go to the settings, and the
     * app password to the keychain. The password is also kept for this session,
     * so the account works where no keychain is available. An empty
     * @p appPassword keeps the stored one.
     */
    Q_SCRIPTABLE void configureAccount(const QString &server, const QString &user, const QString &appPassword);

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
    /** Returns the client, or nullptr when the account is not set up; then the task is cancelled. */
    Client *client();
    void loadPassword();
    /**
     * Handles a failed request for the current task. Returns true when it was
     * handled: an unreachable server defers the task and goes offline for a
     * while, rejected credentials mark the account broken. Refusals are left to
     * the caller.
     */
    bool handleTransientError(const Error &error);
    void refuseChange(const QString &reason);
    void refuseCollection(const Akonadi::Collection &collection, const QString &reason);

    [[nodiscard]] Akonadi::Collection rootCollection();
    [[nodiscard]] Akonadi::Collection folderCollection(const Folder &folder) const;
    [[nodiscard]] Akonadi::Collection feedCollection(const Feed &feed) const;
    [[nodiscard]] static qint64 idFrom(const QString &remoteId, QLatin1StringView prefix);

    QString mPassword;
    bool mPasswordLoaded = false;
    std::unique_ptr<Client> mClient;
};
} // namespace OpusMC::NextcloudNews
