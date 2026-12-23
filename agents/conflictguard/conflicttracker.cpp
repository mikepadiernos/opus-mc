/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "conflicttracker.h"

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::ConflictGuard
{
bool ConflictTracker::know(qint64 item, const QString &remoteRevision)
{
    Entry &entry = mItems[item];
    if (entry.remoteRevision == remoteRevision) {
        return false;
    }
    if (entry.pending) {
        // A change waiting from before a restart keeps the revision it was made on, so
        // its content tells whether the server accepted or replaced it meanwhile.
        return true;
    }
    entry.remoteRevision = remoteRevision;
    entry.current.reset();
    entry.acceptedAt = {};
    return false;
}

std::optional<QByteArray> ConflictTracker::changed(qint64 item, const QByteArray &content, const QString &remoteRevision, const QDateTime &now)
{
    const auto found = mItems.find(item);
    if (found == mItems.end()) {
        // Nothing to compare with: start following it from here.
        mItems.insert(item, Entry{remoteRevision, std::nullopt, content, {}});
        return std::nullopt;
    }
    Entry &entry = *found;
    const QByteArray key = comparable(content);
    if (remoteRevision == entry.remoteRevision) {
        if (entry.current && key == comparable(*entry.current)) {
            // The same version again, as a notification fetched late brings it.
            return std::nullopt;
        }
        const std::optional<QByteArray> before = entry.current;
        const bool justAccepted = entry.acceptedAt.isValid() && entry.acceptedAt.secsTo(now) <= settleSeconds;
        entry.current = content;
        entry.acceptedAt = {};
        if (justAccepted && before) {
            // Accepted, then replaced under the same revision: how the DAV resource settles a conflict.
            return before;
        }
        // Made on this computer; it waits to be sent.
        entry.pending = content;
        return std::nullopt;
    }
    entry.remoteRevision = remoteRevision;
    entry.current = content;
    entry.acceptedAt = {};
    if (!entry.pending) {
        // The server's own change.
        return std::nullopt;
    }
    const QByteArray local = *entry.pending;
    entry.pending.reset();
    if (key == comparable(local)) {
        entry.acceptedAt = now;
        return std::nullopt;
    }
    return local;
}

QByteArray ConflictTracker::comparable(const QByteArray &content)
{
    QByteArray unfolded = content;
    unfolded.replace("\r\n", "\n");
    unfolded.replace("\n ", "");
    unfolded.replace("\n\t", "");
    QByteArray result;
    const QList<QByteArray> lines = unfolded.split('\n');
    for (const QByteArray &line : lines) {
        // Written anew each time the content is serialized, so they say nothing about a change.
        const QByteArray upper = line.toUpper();
        if (upper.startsWith("DTSTAMP") || upper.startsWith("PRODID")) {
            continue;
        }
        result += line + '\n';
    }
    return result;
}

void ConflictTracker::removed(qint64 item)
{
    mItems.remove(item);
}

bool ConflictTracker::isPending(qint64 item) const
{
    const auto found = mItems.constFind(item);
    return found != mItems.cend() && found->pending.has_value();
}

QJsonObject ConflictTracker::toJson() const
{
    QJsonObject saved;
    for (auto it = mItems.cbegin(); it != mItems.cend(); ++it) {
        if (it->pending) {
            saved.insert(QString::number(it.key()),
                         QJsonObject{{u"remoteRevision"_s, it->remoteRevision}, {u"content"_s, QString::fromLatin1(it->pending->toBase64())}});
        }
    }
    return saved;
}

void ConflictTracker::restore(const QJsonObject &saved)
{
    for (auto it = saved.constBegin(); it != saved.constEnd(); ++it) {
        bool ok = false;
        const qint64 item = it.key().toLongLong(&ok);
        const QJsonObject value = it.value().toObject();
        if (!ok || !value.contains(u"content"_s)) {
            continue;
        }
        Entry &entry = mItems[item];
        entry.remoteRevision = value.value(u"remoteRevision"_s).toString();
        entry.pending = QByteArray::fromBase64(value.value(u"content"_s).toString().toLatin1());
        entry.current = entry.pending;
    }
}
}
