/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <QString>

/**
 * The main window's "expire" action. It expires the current folder at once,
 * using the folder's expiry settings; it does not open those settings (the
 * folder menu's "expire_settings" action does).
 */
namespace KMail::ExpireFolderAction
{
/** Returns the action's text. */
[[nodiscard]] QString text();

/**
 * Returns whether @p folder can be expired now: it is a valid, non-virtual
 * mail folder, the user may delete its messages, and @p messageCount (from
 * the folder's statistics) says it holds at least one message.
 */
[[nodiscard]] bool canExpire(const Akonadi::Collection &folder, qint64 messageCount);
}
