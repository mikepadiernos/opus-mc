/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "feedstore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::Feeds
{
namespace
{
constexpr int formatVersion = 1;

QJsonObject toJson(const Subscription &subscription)
{
    const FeedStatus &status = subscription.status;
    return {
        {u"address"_s, subscription.address.toString()},
        {u"title"_s, subscription.title},
        {u"folder"_s, subscription.folder},
        {u"user"_s, subscription.user},
        {u"settings"_s, subscription.settings.toJson()},
        {u"lastUpdate"_s, status.lastUpdate.isValid() ? status.lastUpdate.toString(Qt::ISODate) : QString()},
        {u"errorCount"_s, status.errorCount},
        {u"lastError"_s, status.lastError},
        {u"etag"_s, QString::fromLatin1(status.etag)},
        {u"lastModified"_s, QString::fromLatin1(status.lastModified)},
        {u"site"_s, status.site.toString()},
    };
}

Subscription fromJson(const QJsonObject &object)
{
    Subscription subscription;
    subscription.address = QUrl(object.value("address"_L1).toString());
    subscription.title = object.value("title"_L1).toString();
    subscription.folder = object.value("folder"_L1).toString();
    subscription.user = object.value("user"_L1).toString();
    subscription.settings = FeedSettings::fromJson(object.value("settings"_L1).toObject());
    FeedStatus &status = subscription.status;
    status.lastUpdate = QDateTime::fromString(object.value("lastUpdate"_L1).toString(), Qt::ISODate);
    status.errorCount = object.value("errorCount"_L1).toInt();
    status.lastError = object.value("lastError"_L1).toString();
    status.etag = object.value("etag"_L1).toString().toLatin1();
    status.lastModified = object.value("lastModified"_L1).toString().toLatin1();
    status.site = QUrl(object.value("site"_L1).toString());
    return subscription;
}
} // namespace

FeedStore::FeedStore(const QString &path)
    : mPath(path)
{
}

bool FeedStore::load()
{
    mFolders.clear();
    mSubscriptions.clear();
    QFile file(mPath);
    if (!file.exists()) {
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject() || document.object().value("version"_L1).toInt() != formatVersion) {
        return false;
    }
    const QJsonObject root = document.object();
    for (const QJsonValue &folder : root.value("folders"_L1).toArray()) {
        mFolders.append(folder.toString());
    }
    for (const QJsonValue &feed : root.value("feeds"_L1).toArray()) {
        mSubscriptions.append(fromJson(feed.toObject()));
    }
    return true;
}

bool FeedStore::save() const
{
    QJsonArray feeds;
    for (const Subscription &subscription : mSubscriptions) {
        feeds.append(toJson(subscription));
    }
    const QJsonObject root{
        {u"version"_s, formatVersion},
        {u"folders"_s, QJsonArray::fromStringList(mFolders)},
        {u"feeds"_s, feeds},
    };
    if (!QDir().mkpath(QFileInfo(mPath).absolutePath())) {
        return false;
    }
    QSaveFile file(mPath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(QJsonDocument(root).toJson());
    return file.commit();
}

QStringList FeedStore::folders() const
{
    return mFolders;
}

const QList<Subscription> &FeedStore::subscriptions() const
{
    return mSubscriptions;
}

const Subscription *FeedStore::find(const QUrl &address) const
{
    const auto it = std::find_if(mSubscriptions.cbegin(), mSubscriptions.cend(), [&address](const Subscription &subscription) {
        return subscription.address == address;
    });
    return it == mSubscriptions.cend() ? nullptr : &*it;
}

Subscription *FeedStore::findMutable(const QUrl &address)
{
    return const_cast<Subscription *>(std::as_const(*this).find(address));
}

bool FeedStore::addFolder(const QString &name)
{
    if (name.trimmed().isEmpty() || mFolders.contains(name)) {
        return false;
    }
    mFolders.append(name);
    return true;
}

bool FeedStore::renameFolder(const QString &from, const QString &to)
{
    if (!mFolders.contains(from) || to.trimmed().isEmpty() || (to != from && mFolders.contains(to))) {
        return false;
    }
    mFolders.replace(mFolders.indexOf(from), to);
    for (Subscription &subscription : mSubscriptions) {
        if (subscription.folder == from) {
            subscription.folder = to;
        }
    }
    return true;
}

bool FeedStore::removeFolder(const QString &name)
{
    if (!mFolders.removeOne(name)) {
        return false;
    }
    mSubscriptions.removeIf([&name](const Subscription &subscription) {
        return subscription.folder == name;
    });
    return true;
}

bool FeedStore::addSubscription(const QUrl &address, const QString &title, const QString &folder)
{
    const bool supportedScheme = address.scheme() == "http"_L1 || address.scheme() == "https"_L1;
    if (!address.isValid() || !supportedScheme || find(address) || (!folder.isEmpty() && !mFolders.contains(folder))) {
        return false;
    }
    mSubscriptions.append(Subscription{address, title, folder, {}, {}, {}});
    return true;
}

bool FeedStore::renameSubscription(const QUrl &address, const QString &title)
{
    Subscription *subscription = findMutable(address);
    if (!subscription) {
        return false;
    }
    subscription->title = title;
    return true;
}

bool FeedStore::moveSubscription(const QUrl &address, const QString &folder)
{
    Subscription *subscription = findMutable(address);
    if (!subscription || (!folder.isEmpty() && !mFolders.contains(folder))) {
        return false;
    }
    subscription->folder = folder;
    return true;
}

bool FeedStore::removeSubscription(const QUrl &address)
{
    return mSubscriptions.removeIf([&address](const Subscription &subscription) {
        return subscription.address == address;
    }) > 0;
}

QJsonObject FeedSettings::toJson() const
{
    QJsonObject object;
    if (!updates) {
        object.insert(u"updates"_s, false);
    }
    if (updatedBecomesUnread) {
        object.insert(u"updatedBecomesUnread"_s, true);
    }
    if (markReadAfterDays > 0) {
        object.insert(u"markReadAfterDays"_s, markReadAfterDays);
    }
    if (!filters.isEmpty()) {
        object.insert(u"filters"_s, QJsonArray::fromStringList(filters));
    }
    if (order != FeedOrder::Default) {
        object.insert(u"order"_s, order == FeedOrder::NewestFirst ? u"newest"_s : u"oldest"_s);
    }
    if (fullText) {
        object.insert(u"fullText"_s, true);
    }
    return object;
}

FeedSettings FeedSettings::fromJson(const QJsonObject &object)
{
    FeedSettings settings;
    settings.updates = object.value("updates"_L1).toBool(true);
    settings.updatedBecomesUnread = object.value("updatedBecomesUnread"_L1).toBool(false);
    settings.markReadAfterDays = qMax(0, object.value("markReadAfterDays"_L1).toInt());
    const QJsonArray filters = object.value("filters"_L1).toArray();
    for (const QJsonValue &filter : filters) {
        if (const QString word = filter.toString().trimmed(); !word.isEmpty()) {
            settings.filters.append(word);
        }
    }
    const QString order = object.value("order"_L1).toString();
    settings.order = order == "newest"_L1 ? FeedOrder::NewestFirst : order == "oldest"_L1 ? FeedOrder::OldestFirst : FeedOrder::Default;
    settings.fullText = object.value("fullText"_L1).toBool(false);
    return settings;
}

bool FeedStore::setSettings(const QUrl &address, const FeedSettings &settings)
{
    Subscription *subscription = findMutable(address);
    if (!subscription) {
        return false;
    }
    subscription->settings = settings;
    return true;
}

bool FeedStore::setUser(const QUrl &address, const QString &user)
{
    Subscription *subscription = findMutable(address);
    if (!subscription) {
        return false;
    }
    subscription->user = user;
    return true;
}

bool FeedStore::setStatus(const QUrl &address, const FeedStatus &status)
{
    Subscription *subscription = findMutable(address);
    if (!subscription) {
        return false;
    }
    subscription->status = status;
    return true;
}
}
