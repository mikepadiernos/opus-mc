/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QString>

#include <optional>

class QIODevice;

/**
 * Reads how many changes an Akonadi resource still has to send (#255).
 *
 * Akonadi records changes made while a resource is offline or busy in a journal
 * next to the resource's settings, and the resource replays them in order. The
 * journal starts with the number of recorded changes and, since version 1, how
 * many of them were already replayed. Only that header is read; nothing is
 * written. Reading needs no network and does not wake the resource.
 */
namespace KMail::ChangeJournal
{
/** Returns the journal path of the resource @p identifier. */
[[nodiscard]] QString path(const QString &identifier);

/** Returns the number of changes still waiting in @p journal, or nothing when its header cannot be read. */
[[nodiscard]] std::optional<qint64> pendingChanges(QIODevice &journal);

/** As above for the journal file at @p path; a missing file means no changes are waiting. */
[[nodiscard]] std::optional<qint64> pendingChanges(const QString &path);
}
