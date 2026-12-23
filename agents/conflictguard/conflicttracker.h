/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QString>

#include <optional>

namespace OpusMC::ConflictGuard
{
/**
 * Follows the items of a synchronized resource to notice when a change made on
 * this computer is replaced by the server's version instead of being sent
 * (#281).
 *
 * Every change of an item arrives with its content and remote revision (the
 * server's version tag). A change that keeps the remote revision was made on
 * this computer and waits to be sent. A change that brings a new remote
 * revision comes from the resource: with the same content it means the server
 * accepted the local change; with other content it means the server's version
 * replaced it. KDE's DAV resource resolves a conflict by first accepting the
 * local change under the server's revision and then replacing its content, so
 * other content under that same revision shortly after an acceptance counts as
 * a replacement too. In doubt the local version is reported, so it is kept.
 *
 * Contents are compared without the lines that are written anew on every
 * serialization, such as DTSTAMP.
 */
class ConflictTracker
{
public:
    /** How long after an acceptance a replacement under the same revision still counts as a conflict. */
    static constexpr int settleSeconds = 10;

    /**
     * Records the remote revision of an item that is already stored, before its changes arrive.
     * Returns true when a change waiting from before a restart was settled meanwhile; pass the
     * item's content to changed() then to learn how.
     */
    [[nodiscard]] bool know(qint64 item, const QString &remoteRevision);

    /** Handles a change of @p item; returns the local version the server replaced, when there is one. */
    [[nodiscard]] std::optional<QByteArray> changed(qint64 item, const QByteArray &content, const QString &remoteRevision, const QDateTime &now);

    /** Forgets an item that was removed. */
    void removed(qint64 item);

    /** Whether a change of @p item made on this computer still waits to be accepted. */
    [[nodiscard]] bool isPending(qint64 item) const;

    /** The changes still waiting, which must survive a restart while offline. */
    [[nodiscard]] QJsonObject toJson() const;
    void restore(const QJsonObject &saved);

    /** The content with line folding undone and the lines that change on every serialization left out. */
    [[nodiscard]] static QByteArray comparable(const QByteArray &content);

private:
    struct Entry {
        QString remoteRevision;
        /** The local change waiting to be sent. */
        std::optional<QByteArray> pending;
        /** The last version seen. */
        std::optional<QByteArray> current;
        /** When the server accepted the current version, a local change. */
        QDateTime acceptedAt;
    };
    QHash<qint64, Entry> mItems;
};
}
