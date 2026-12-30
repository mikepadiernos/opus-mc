/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "nextcloudsignin.h"

#include <QList>
#include <QString>
#include <QUrl>

#include <functional>
#include <optional>

class QObject;

/**
 * Nextcloud and ownCloud accounts from KDE Online Accounts (#455), offered in
 * the Accounts window after the user opts in. Opus MC only reads them: the
 * server and user when listing, and the password only for the account the
 * user picks. The accounts it then sets up keep their own copy of the
 * password, so removing them never changes the desktop account.
 *
 * Reading Online Accounts needs KAccounts; without it, isAvailable() is false
 * and nothing is listed.
 */
namespace KMail::OnlineAccounts
{
/** A Nextcloud or ownCloud account in KDE Online Accounts. */
struct Entry {
    quint32 id = 0;
    /** "nextcloud" or "owncloud". */
    QString provider;
    QUrl server;
    QString user;

    /** Returns a name for choosing it, such as "mike on cloud.example.org (Nextcloud)". */
    [[nodiscard]] QString displayName() const;
};

/** Returns whether Opus MC was built with KDE Online Accounts support. */
[[nodiscard]] bool isAvailable();

/**
 * Returns the entry for an Online Accounts account with @p provider and its
 * "server" setting, or nothing unless it is a Nextcloud or ownCloud account
 * with a usable server address. @p displayName is the user, as KDE's
 * Nextcloud and ownCloud providers name accounts.
 */
[[nodiscard]] std::optional<Entry> entryFrom(quint32 id, const QString &provider, const QString &displayName, const QString &server);

/** Returns the enabled Nextcloud and ownCloud accounts in KDE Online Accounts, or none without KAccounts. */
[[nodiscard]] QList<Entry> nextcloudEntries();

/**
 * Reads @p entry's user and password from Online Accounts, and calls @p done
 * with them as Nextcloud credentials, or with the reason it could not.
 */
void credentials(const Entry &entry, QObject *context, std::function<void(const QString &error, const NextcloudSignIn::Credentials &credentials)> done);
} // namespace KMail::OnlineAccounts
