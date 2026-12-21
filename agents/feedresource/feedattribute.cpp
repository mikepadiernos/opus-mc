/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "feedattribute.h"

#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Feeds
{
FeedAttribute::FeedAttribute() = default;

FeedAttribute::FeedAttribute(const QUrl &address, const FeedStatus &status)
    : mAddress(address)
    , mStatus(status)
{
}

QUrl FeedAttribute::address() const
{
    return mAddress;
}

FeedStatus FeedAttribute::status() const
{
    return mStatus;
}

QByteArray FeedAttribute::type() const
{
    return "OpusMCFeed";
}

Akonadi::Attribute *FeedAttribute::clone() const
{
    return new FeedAttribute(mAddress, mStatus);
}

QByteArray FeedAttribute::serialized() const
{
    const QJsonObject object{
        {u"address"_s, mAddress.toString()},
        {u"lastUpdate"_s, mStatus.lastUpdate.isValid() ? mStatus.lastUpdate.toString(Qt::ISODate) : QString()},
        {u"errorCount"_s, mStatus.errorCount},
        {u"lastError"_s, mStatus.lastError},
    };
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

void FeedAttribute::deserialize(const QByteArray &data)
{
    const QJsonObject object = QJsonDocument::fromJson(data).object();
    mAddress = QUrl(object.value("address"_L1).toString());
    mStatus = {};
    mStatus.lastUpdate = QDateTime::fromString(object.value("lastUpdate"_L1).toString(), Qt::ISODate);
    mStatus.errorCount = object.value("errorCount"_L1).toInt();
    mStatus.lastError = object.value("lastError"_L1).toString();
}
}
