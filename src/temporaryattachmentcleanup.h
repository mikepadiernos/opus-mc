/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDateTime>
#include <QString>

namespace KMail::TemporaryAttachmentCleanup
{
/** The name prefix of the temporary copies the message reader makes of opened attachments. */
inline constexpr QLatin1StringView prefix{"kmail_messageviewer_"};

/**
 * Removes this user's temporary attachment copies in @p tempPath that were
 * last changed before @p olderThan, and returns how many were removed.
 *
 * The reader removes its copies itself shortly after showing another message;
 * this catches copies left behind when the app did not get to, for example
 * after a crash (#265).
 */
int removeStale(const QString &tempPath, const QDateTime &olderThan);
}
