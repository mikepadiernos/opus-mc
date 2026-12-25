/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextcloudnewsclient.h"

#include <KLocalizedString>

#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QTimeZone>
#include <QUrlQuery>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace OpusMC::NextcloudNews
{
namespace
{
std::optional<QJsonObject> object(const QByteArray &json)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return std::nullopt;
    }
    return document.object();
}

QDateTime fromSeconds(const QJsonValue &value)
{
    const qint64 seconds = value.toInteger();
    return seconds > 0 ? QDateTime::fromSecsSinceEpoch(seconds, QTimeZone::UTC) : QDateTime();
}

QUrl urlOf(const QJsonValue &value)
{
    return value.isString() && !value.toString().isEmpty() ? QUrl(value.toString()) : QUrl();
}

Folder folderFrom(const QJsonObject &json)
{
    return {json.value("id"_L1).toInteger(), json.value("name"_L1).toString()};
}

Feed feedFrom(const QJsonObject &json)
{
    Feed feed;
    feed.id = json.value("id"_L1).toInteger();
    feed.url = urlOf(json.value("url"_L1));
    feed.title = json.value("title"_L1).toString();
    feed.link = urlOf(json.value("link"_L1));
    feed.folderId = json.value("folderId"_L1).toInteger();
    feed.unreadCount = json.value("unreadCount"_L1).toInt();
    feed.pinned = json.value("pinned"_L1).toBool();
    feed.ordering = json.value("ordering"_L1).toInt();
    feed.updateErrorCount = json.value("updateErrorCount"_L1).toInt();
    feed.lastUpdateError = json.value("lastUpdateError"_L1).toString();
    return feed;
}

Item itemFrom(const QJsonObject &json)
{
    Item item;
    item.id = json.value("id"_L1).toInteger();
    item.feedId = json.value("feedId"_L1).toInteger();
    item.guid = json.value("guid"_L1).toString();
    item.guidHash = json.value("guidHash"_L1).toString();
    item.url = urlOf(json.value("url"_L1));
    item.title = json.value("title"_L1).toString();
    item.author = json.value("author"_L1).toString();
    item.published = fromSeconds(json.value("pubDate"_L1));
    item.updated = fromSeconds(json.value("updatedDate"_L1));
    item.body = json.value("body"_L1).toString();
    item.unread = json.value("unread"_L1).toBool(true);
    item.starred = json.value("starred"_L1).toBool();
    item.lastModified = json.value("lastModified"_L1).toInteger();
    item.fingerprint = json.value("fingerprint"_L1).toString();
    return item;
}

/** Returns the objects in the array @p key of @p json, or nothing when it is not an array of objects. */
std::optional<QList<QJsonObject>> objects(const QByteArray &json, QLatin1StringView key)
{
    const auto document = object(json);
    if (!document || !document->value(key).isArray()) {
        return std::nullopt;
    }
    QList<QJsonObject> result;
    const QJsonArray array = document->value(key).toArray();
    for (const QJsonValue &value : array) {
        if (!value.isObject()) {
            return std::nullopt;
        }
        result.append(value.toObject());
    }
    return result;
}

QJsonValue folderValue(qint64 folderId)
{
    return folderId > 0 ? QJsonValue(folderId) : QJsonValue(QJsonValue::Null);
}

QByteArray jsonBody(const QJsonObject &body)
{
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

Error invalidResponse()
{
    return {Error::Kind::InvalidResponse, 200, i18nc("@info", "The server's answer is not what the News API describes.")};
}

QString serverMessage(const QByteArray &body)
{
    if (const auto json = object(body)) {
        const QString message = json->value("message"_L1).toString();
        if (!message.isEmpty()) {
            return message;
        }
    }
    return {};
}
} // namespace

OpusMC::Feeds::Article toArticle(const Item &item)
{
    OpusMC::Feeds::Article article;
    article.id = item.guid.isEmpty() ? item.guidHash : item.guid;
    article.title = item.title;
    article.link = item.url;
    article.author = item.author;
    article.published = item.published;
    article.updated = item.updated;
    article.content = item.body;
    return article;
}

std::optional<QList<Folder>> parseFolders(const QByteArray &json)
{
    const auto list = objects(json, "folders"_L1);
    if (!list) {
        return std::nullopt;
    }
    QList<Folder> folders;
    for (const QJsonObject &entry : *list) {
        folders.append(folderFrom(entry));
    }
    return folders;
}

std::optional<FeedList> parseFeeds(const QByteArray &json)
{
    const auto list = objects(json, "feeds"_L1);
    if (!list) {
        return std::nullopt;
    }
    FeedList result;
    for (const QJsonObject &entry : *list) {
        result.feeds.append(feedFrom(entry));
    }
    const QJsonObject document = *object(json);
    result.starredCount = document.value("starredCount"_L1).toInt();
    result.newestItemId = document.value("newestItemId"_L1).toInteger();
    return result;
}

std::optional<QList<Item>> parseItems(const QByteArray &json)
{
    const auto list = objects(json, "items"_L1);
    if (!list) {
        return std::nullopt;
    }
    QList<Item> items;
    for (const QJsonObject &entry : *list) {
        items.append(itemFrom(entry));
    }
    return items;
}

Client::Client(const Account &account, QObject *parent)
    : QObject(parent)
    , mAccount(account)
    , mNetwork(new QNetworkAccessManager(this))
{
    // The password is only for this server, so redirects are reported, not followed.
    mNetwork->setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
    mNetwork->setTransferTimeout(defaultTimeoutSeconds * 1000);
}

Client::~Client() = default;

bool Client::isSecure(const QUrl &server)
{
    if (!server.isValid() || server.host().isEmpty()) {
        return false;
    }
    const QString scheme = server.scheme().toLower();
    if (scheme == "https"_L1) {
        return true;
    }
    if (scheme != "http"_L1) {
        return false;
    }
    if (server.host().compare("localhost"_L1, Qt::CaseInsensitive) == 0) {
        return true;
    }
    const QHostAddress address(server.host());
    return !address.isNull() && address.isLoopback();
}

QUrl Client::apiBase(const QUrl &server)
{
    QUrl base = server.adjusted(QUrl::StripTrailingSlash | QUrl::RemoveQuery | QUrl::RemoveFragment | QUrl::RemoveUserInfo);
    base.setPath(base.path() + u"/index.php/apps/news/api/v1-3"_s);
    return base;
}

void Client::setTimeoutSeconds(int seconds)
{
    mNetwork->setTransferTimeout(std::max(1, seconds) * 1000);
}

void Client::send(Method method,
                  const QString &path,
                  const QList<std::pair<QString, QString>> &query,
                  const QByteArray &body,
                  std::function<void(const Error &, const QByteArray &)> done)
{
    if (!isSecure(mAccount.server)) {
        done({Error::Kind::Insecure, 0, i18nc("@info", "Nextcloud accounts need an https address, so the app password is never sent unencrypted.")}, {});
        return;
    }
    QUrl url = apiBase(mAccount.server);
    url.setPath(url.path() + path);
    if (!query.isEmpty()) {
        QUrlQuery urlQuery;
        for (const auto &[name, value] : query) {
            urlQuery.addQueryItem(name, value);
        }
        url.setQuery(urlQuery);
    }

    QNetworkRequest request(url);
    request.setRawHeader("Authorization", "Basic " + (mAccount.user + u':' + mAccount.appPassword).toUtf8().toBase64());
    request.setRawHeader("OCS-APIRequest", "true");
    request.setRawHeader("Accept", "application/json");
    if (!body.isEmpty()) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json"_ba);
    }

    QNetworkReply *reply = nullptr;
    switch (method) {
    case Method::Get:
        reply = mNetwork->get(request);
        break;
    case Method::Post:
        reply = mNetwork->post(request, body);
        break;
    case Method::Put:
        reply = mNetwork->put(request, body);
        break;
    case Method::Delete:
        reply = mNetwork->deleteResource(request);
        break;
    }

    const bool versionCheck = path == "/version"_L1;
    connect(reply, &QNetworkReply::finished, this, [reply, versionCheck, done = std::move(done)]() {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray content = reply->readAll();
        if (status == 0) {
            const bool timedOut = reply->error() == QNetworkReply::OperationCanceledError || reply->error() == QNetworkReply::TimeoutError;
            done({Error::Kind::Unreachable,
                  0,
                  timedOut ? i18nc("@info", "The Nextcloud server did not answer in time.")
                           : i18nc("@info %1 is the network error", "The Nextcloud server cannot be reached: %1", reply->errorString())},
                 {});
            return;
        }
        if (status >= 300 && status < 400) {
            const QUrl target = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
            done({Error::Kind::Redirected,
                  status,
                  i18nc("@info %1 is a web address", "The server moved to %1. Update the account's address.", target.toDisplayString())},
                 {});
            return;
        }
        if (status == 401) {
            done({Error::Kind::Unauthorized, status, i18nc("@info", "Nextcloud rejected the user name or app password. Sign in again.")}, {});
            return;
        }
        if (status == 404 && versionCheck) {
            done({Error::Kind::NewsMissing, status, i18nc("@info", "This Nextcloud server has no News app, or one too old for this version of Opus MC.")}, {});
            return;
        }
        if (status >= 500) {
            const QString message = serverMessage(content);
            done({Error::Kind::Server,
                  status,
                  message.isEmpty() ? i18nc("@info %1 is an HTTP status", "The Nextcloud server failed (HTTP %1). Try again later.", status)
                                    : i18nc("@info %1 is the server's message", "The Nextcloud server failed: %1", message)},
                 {});
            return;
        }
        if (status >= 400) {
            const QString message = serverMessage(content);
            done({Error::Kind::Rejected,
                  status,
                  message.isEmpty() ? i18nc("@info %1 is an HTTP status", "Nextcloud refused the request (HTTP %1).", status)
                                    : i18nc("@info %1 is the server's message", "Nextcloud refused the request: %1", message)},
                 {});
            return;
        }
        done({}, content);
    });
}

void Client::version(std::function<void(const Error &, const QString &)> done)
{
    send(Method::Get, u"/version"_s, {}, {}, [done](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto json = object(body);
        const QString version = json ? json->value("version"_L1).toString() : QString();
        if (version.isEmpty()) {
            done(invalidResponse(), {});
            return;
        }
        done({}, version);
    });
}

void Client::folders(std::function<void(const Error &, const QList<Folder> &)> done)
{
    send(Method::Get, u"/folders"_s, {}, {}, [done](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto folders = parseFolders(body);
        folders ? done({}, *folders) : done(invalidResponse(), {});
    });
}

void Client::createFolder(const QString &name, std::function<void(const Error &, const Folder &)> done)
{
    send(Method::Post, u"/folders"_s, {}, jsonBody({{u"name"_s, name}}), [done](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto folders = parseFolders(body);
        if (!folders || folders->isEmpty()) {
            done(invalidResponse(), {});
            return;
        }
        done({}, folders->constFirst());
    });
}

namespace
{
std::function<void(const Error &, const QByteArray &)> ignoreBody(Client::Done done)
{
    return [done = std::move(done)](const Error &error, const QByteArray &) {
        done(error);
    };
}
} // namespace

void Client::renameFolder(qint64 folderId, const QString &name, Done done)
{
    send(Method::Put, u"/folders/%1"_s.arg(folderId), {}, jsonBody({{u"name"_s, name}}), ignoreBody(std::move(done)));
}

void Client::deleteFolder(qint64 folderId, Done done)
{
    send(Method::Delete, u"/folders/%1"_s.arg(folderId), {}, {}, ignoreBody(std::move(done)));
}

void Client::markFolderRead(qint64 folderId, qint64 newestItemId, Done done)
{
    send(Method::Post, u"/folders/%1/read"_s.arg(folderId), {}, jsonBody({{u"newestItemId"_s, newestItemId}}), ignoreBody(std::move(done)));
}

void Client::feeds(std::function<void(const Error &, const FeedList &)> done)
{
    send(Method::Get, u"/feeds"_s, {}, {}, [done](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto feeds = parseFeeds(body);
        feeds ? done({}, *feeds) : done(invalidResponse(), {});
    });
}

void Client::addFeed(const QUrl &url, qint64 folderId, std::function<void(const Error &, const Feed &)> done)
{
    const QJsonObject body{{u"url"_s, url.toString(QUrl::FullyEncoded)}, {u"folderId"_s, folderValue(folderId)}};
    send(Method::Post, u"/feeds"_s, {}, jsonBody(body), [done](const Error &error, const QByteArray &response) {
        if (error) {
            done(error, {});
            return;
        }
        const auto feeds = parseFeeds(response);
        if (!feeds || feeds->feeds.isEmpty()) {
            done(invalidResponse(), {});
            return;
        }
        done({}, feeds->feeds.constFirst());
    });
}

void Client::renameFeed(qint64 feedId, const QString &title, Done done)
{
    send(Method::Post, u"/feeds/%1/rename"_s.arg(feedId), {}, jsonBody({{u"feedTitle"_s, title}}), ignoreBody(std::move(done)));
}

void Client::moveFeed(qint64 feedId, qint64 folderId, Done done)
{
    send(Method::Post, u"/feeds/%1/move"_s.arg(feedId), {}, jsonBody({{u"folderId"_s, folderValue(folderId)}}), ignoreBody(std::move(done)));
}

void Client::deleteFeed(qint64 feedId, Done done)
{
    send(Method::Delete, u"/feeds/%1"_s.arg(feedId), {}, {}, ignoreBody(std::move(done)));
}

void Client::markFeedRead(qint64 feedId, qint64 newestItemId, Done done)
{
    send(Method::Post, u"/feeds/%1/read"_s.arg(feedId), {}, jsonBody({{u"newestItemId"_s, newestItemId}}), ignoreBody(std::move(done)));
}

void Client::items(const ItemQuery &query, std::function<void(const Error &, const QList<Item> &)> done)
{
    const QList<std::pair<QString, QString>> parameters{
        {u"batchSize"_s, QString::number(query.batchSize)},
        {u"offset"_s, QString::number(query.offset)},
        {u"type"_s, QString::number(static_cast<int>(query.type))},
        {u"id"_s, QString::number(query.id)},
        {u"getRead"_s, query.includeRead ? u"true"_s : u"false"_s},
        {u"oldestFirst"_s, query.oldestFirst ? u"true"_s : u"false"_s},
    };
    send(Method::Get, u"/items"_s, parameters, {}, [done](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto items = parseItems(body);
        items ? done({}, *items) : done(invalidResponse(), {});
    });
}

void Client::updatedItems(qint64 lastModified, ItemQuery::Type type, qint64 id, std::function<void(const Error &, const QList<Item> &)> done)
{
    const QList<std::pair<QString, QString>> parameters{
        {u"lastModified"_s, QString::number(lastModified)},
        {u"type"_s, QString::number(static_cast<int>(type))},
        {u"id"_s, QString::number(id)},
    };
    send(Method::Get, u"/items/updated"_s, parameters, {}, [done](const Error &error, const QByteArray &body) {
        if (error) {
            done(error, {});
            return;
        }
        const auto items = parseItems(body);
        items ? done({}, *items) : done(invalidResponse(), {});
    });
}

void Client::changeItems(ItemChange change, const QList<qint64> &itemIds, Done done)
{
    if (itemIds.isEmpty()) {
        done({});
        return;
    }
    QString action;
    switch (change) {
    case ItemChange::Read:
        action = u"read"_s;
        break;
    case ItemChange::Unread:
        action = u"unread"_s;
        break;
    case ItemChange::Star:
        action = u"star"_s;
        break;
    case ItemChange::Unstar:
        action = u"unstar"_s;
        break;
    }
    QJsonArray ids;
    for (const qint64 id : itemIds) {
        ids.append(id);
    }
    send(Method::Post, u"/items/%1/multiple"_s.arg(action), {}, jsonBody({{u"itemIds"_s, ids}}), ignoreBody(std::move(done)));
}
} // namespace OpusMC::NextcloudNews
