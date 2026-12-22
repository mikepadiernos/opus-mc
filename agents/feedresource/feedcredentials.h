/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QString>
#include <QUrl>

#include <functional>
#include <optional>

class QObject;

/**
 * Passwords of protected feeds, kept only in the system keychain (KWallet on
 * Plasma) and keyed by feed address. The user name is part of the feed's
 * settings; the password never goes into Akonadi, configuration files, logs,
 * or OPML. Without a keychain, reading and writing fail with a reason; there
 * is no plain-text fallback.
 */
namespace OpusMC::Feeds::FeedCredentials
{
/** The keychain service the passwords are stored under. */
[[nodiscard]] QString keychainService();

/**
 * Reads the password of the feed at @p address and calls @p done once, unless
 * @p context is gone by then, with the password or, when there is none or the
 * keychain is unavailable, nothing and a reason.
 */
void readPassword(const QUrl &address, QObject *context, std::function<void(const std::optional<QString> &password, const QString &error)> done);

/** Stores @p password for the feed at @p address and calls @p done once with whether it worked and why not. */
void writePassword(const QUrl &address, const QString &password, QObject *context, std::function<void(bool stored, const QString &error)> done);

/** Removes the password of the feed at @p address, if there is one. */
void removePassword(const QUrl &address);
}
