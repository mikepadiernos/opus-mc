/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "changejournal.h"

#include <Akonadi/ServerManager>

#include <QDataStream>
#include <QFile>

using namespace Qt::Literals::StringLiterals;

namespace KMail::ChangeJournal
{
namespace
{
// Layout of Akonadi's ChangeRecorderJournal header.
constexpr quint64 sizeMask = Q_UINT64_C(0x0000FFFFFFFF);
constexpr quint64 versionMask = Q_UINT64_C(0xFFFF00000000);
}

QString path(const QString &identifier)
{
    return Akonadi::ServerManager::agentConfigFilePath(identifier) + u"_changes.dat"_s;
}

std::optional<qint64> pendingChanges(QIODevice &journal)
{
    QDataStream stream(&journal);
    stream.setVersion(QDataStream::Qt_4_6);
    quint64 sizeAndVersion = 0;
    stream >> sizeAndVersion;
    if (stream.status() != QDataStream::Ok) {
        return std::nullopt;
    }
    const quint64 size = sizeAndVersion & sizeMask;
    const quint64 version = (sizeAndVersion & versionMask) >> 32;
    quint64 replayed = 0;
    if (version >= 1) {
        stream >> replayed;
        if (stream.status() != QDataStream::Ok || replayed > size) {
            return std::nullopt;
        }
    }
    return static_cast<qint64>(size - replayed);
}

std::optional<qint64> pendingChanges(const QString &path)
{
    QFile file(path);
    if (!file.exists()) {
        return 0;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    if (file.size() == 0) {
        return 0;
    }
    return pendingChanges(file);
}
}
