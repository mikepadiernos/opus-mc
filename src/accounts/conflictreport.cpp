/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "conflictreport.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

using namespace Qt::Literals::StringLiterals;

namespace KMail::ConflictReport
{
QString path()
{
    // The agent is unique, so its identifier is its type's.
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/opus-mc/conflictguard/akonadi_opusmc_conflictguard_agent.json"_s;
}

QList<Conflict> parse(const QByteArray &json)
{
    QList<Conflict> conflicts;
    const QJsonArray entries = QJsonDocument::fromJson(json).object().value(u"conflicts"_s).toArray();
    for (const QJsonValue &value : entries) {
        const QJsonObject entry = value.toObject();
        Conflict conflict;
        conflict.account = entry.value(u"account"_s).toString();
        conflict.title = entry.value(u"title"_s).toString();
        conflict.time = QDateTime::fromString(entry.value(u"time"_s).toString(), Qt::ISODate);
        conflict.kept = entry.value(u"kept"_s).toBool(true);
        if (!conflict.account.isEmpty() && conflict.time.isValid()) {
            conflicts.append(conflict);
        }
    }
    return conflicts;
}

QList<Conflict> read(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return parse(file.readAll());
}

QList<Conflict> unseen(const QList<Conflict> &conflicts, const QString &account, const QDateTime &seen)
{
    QList<Conflict> found;
    for (const Conflict &conflict : conflicts) {
        if (conflict.account == account && (!seen.isValid() || conflict.time > seen)) {
            found.append(conflict);
        }
    }
    return found;
}
}
