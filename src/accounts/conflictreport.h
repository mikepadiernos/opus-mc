/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>

/**
 * Reads the conflicts the conflict guard agent recorded (#255, #281): items
 * changed on this computer and on the server, where the server's version was
 * kept and the local one stored as a conflict copy next to it. The agent writes
 * them to its file in the generic data location; this only reads it, so it
 * needs no network and does not wake the agent.
 */
namespace KMail::ConflictReport
{
struct Conflict {
    /** The identifier of the account's Akonadi resource. */
    QString account;
    /** The item's title, or an empty string when it has none. */
    QString title;
    QDateTime time;
    /** Whether the local version was stored as a copy. */
    bool kept = true;

    bool operator==(const Conflict &) const = default;
};

/** Returns the path of the conflict guard agent's file. */
[[nodiscard]] QString path();

/** Returns the conflicts in the agent's file content @p json, oldest first; damaged entries are left out. */
[[nodiscard]] QList<Conflict> parse(const QByteArray &json);

/** As above for the file at @p path; a missing file means no conflicts. */
[[nodiscard]] QList<Conflict> read(const QString &path);

/** Returns the conflicts of @p account after @p seen; an invalid @p seen means all of them. */
[[nodiscard]] QList<Conflict> unseen(const QList<Conflict> &conflicts, const QString &account, const QDateTime &seen);
}
