/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "feedparser.h"

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

#include <functional>
#include <optional>

class QNetworkAccessManager;
class QNetworkReply;

namespace OpusMC::NextcloudNews
{
/** A Nextcloud account as the News client needs it. */
struct Account {
    /** The server address, such as https://cloud.example.org; a subdirectory install is kept. */
    QUrl server;
    QString user;
    /** An app password; never put in URLs or logs. */
    QString appPassword;
};

/** Why a request failed; None when it did not. */
struct Error {
    enum class Kind {
        None,
        /** The address is not https, and not a server on this computer; nothing was sent. */
        Insecure,
        /** The server could not be reached, or did not answer in time. */
        Unreachable,
        /** The server rejected the user name or app password. */
        Unauthorized,
        /** The server has no News app, or one too old for API v1.3. */
        NewsMissing,
        /** The server redirected the request; the account should use the new address. */
        Redirected,
        /** The server refused the change, for example a duplicate folder name. */
        Rejected,
        /** The server failed, or is in maintenance. */
        Server,
        /** The answer was not what API v1.3 describes. */
        InvalidResponse,
    };
    Kind kind = Kind::None;
    /** HTTP status, or 0 when there was none. */
    int httpStatus = 0;
    /** User-facing explanation. */
    QString message;

    [[nodiscard]] explicit operator bool() const
    {
        return kind != Kind::None;
    }
};

struct Folder {
    qint64 id = 0;
    QString name;
};

struct Feed {
    qint64 id = 0;
    QUrl url;
    QString title;
    /** The site the feed belongs to; may be empty. */
    QUrl link;
    /** 0 for the top level. */
    qint64 folderId = 0;
    int unreadCount = 0;
    bool pinned = false;
    /** The feed's own article order: 0 follows the reader's choice, 1 lists the oldest first, 2 the newest first. */
    int ordering = 0;
    int updateErrorCount = 0;
    QString lastUpdateError;
};

/** The feed list with the counters the server sends alongside it. */
struct FeedList {
    QList<Feed> feeds;
    int starredCount = 0;
    /** Newest item id the server knows; mark-read requests use it. */
    qint64 newestItemId = 0;
};

struct Item {
    qint64 id = 0;
    qint64 feedId = 0;
    QString guid;
    QString guidHash;
    QUrl url;
    QString title;
    QString author;
    QDateTime published;
    QDateTime updated;
    /** HTML content. */
    QString body;
    bool unread = true;
    bool starred = false;
    /**
     * The server's change stamp. Its unit differs between News versions, so it
     * is only compared and sent back to updatedItems().
     */
    qint64 lastModified = 0;
    QString fingerprint;
};

/** What items() returns. */
struct ItemQuery {
    enum class Type {
        Feed = 0,
        Folder = 1,
        Starred = 2,
        All = 3,
    };
    Type type = Type::All;
    /** Feed or folder id; ignored for Starred and All. */
    qint64 id = 0;
    /** Items per request; -1 asks for all of them. */
    int batchSize = 200;
    /** Return items with ids below this one; 0 starts with the newest. */
    qint64 offset = 0;
    bool includeRead = true;
    bool oldestFirst = false;
};

/** Changes to the read and starred state of items. */
enum class ItemChange {
    Read,
    Unread,
    Star,
    Unstar,
};

/** Converts @p item to the feed reader's article, so both sources share the reader. */
[[nodiscard]] OpusMC::Feeds::Article toArticle(const Item &item);

/** Parsers for API v1.3 responses; nothing when the document does not match. */
[[nodiscard]] std::optional<QList<Folder>> parseFolders(const QByteArray &json);
[[nodiscard]] std::optional<FeedList> parseFeeds(const QByteArray &json);
[[nodiscard]] std::optional<QList<Item>> parseItems(const QByteArray &json);

/**
 * Talks to the Nextcloud News app through its
 * [API v1.3](https://nextcloud.github.io/news/development/api/api-v1-3/).
 *
 * Every call is asynchronous and calls its callback exactly once. Requests go
 * only to https addresses, or plain http on this computer; the app password
 * travels in the Authorization header. Redirects are not followed, so the
 * password never reaches another address; they are reported as Redirected.
 * Item queries can be slow on large accounts, so the timeout is generous.
 */
class Client : public QObject
{
    Q_OBJECT
public:
    /** Seconds without network progress before a request fails. */
    static constexpr int defaultTimeoutSeconds = 120;

    explicit Client(const Account &account, QObject *parent = nullptr);
    ~Client() override;

    /** Returns whether requests to @p server may be sent: https, or http on this computer. */
    [[nodiscard]] static bool isSecure(const QUrl &server);

    /** Returns the API v1.3 base address for @p server. */
    [[nodiscard]] static QUrl apiBase(const QUrl &server);

    void setTimeoutSeconds(int seconds);

    using Done = std::function<void(const Error &)>;

    /** Reads the News app version; NewsMissing when the API is absent. */
    void version(std::function<void(const Error &, const QString &version)> done);

    void folders(std::function<void(const Error &, const QList<Folder> &)> done);
    void createFolder(const QString &name, std::function<void(const Error &, const Folder &)> done);
    void renameFolder(qint64 folderId, const QString &name, Done done);
    /** Deletes the folder and, on the server, every feed in it. */
    void deleteFolder(qint64 folderId, Done done);
    void markFolderRead(qint64 folderId, qint64 newestItemId, Done done);

    void feeds(std::function<void(const Error &, const FeedList &)> done);
    /** Subscribes to @p url in @p folderId (0 for the top level); the server downloads it first. */
    void addFeed(const QUrl &url, qint64 folderId, std::function<void(const Error &, const Feed &)> done);
    void renameFeed(qint64 feedId, const QString &title, Done done);
    void moveFeed(qint64 feedId, qint64 folderId, Done done);
    void deleteFeed(qint64 feedId, Done done);
    void markFeedRead(qint64 feedId, qint64 newestItemId, Done done);

    void items(const ItemQuery &query, std::function<void(const Error &, const QList<Item> &)> done);
    /** Returns items changed after @p lastModified, a stamp from an earlier Item. */
    void updatedItems(qint64 lastModified, ItemQuery::Type type, qint64 id, std::function<void(const Error &, const QList<Item> &)> done);
    void changeItems(ItemChange change, const QList<qint64> &itemIds, Done done);

private:
    enum class Method {
        Get,
        Post,
        Put,
        Delete,
    };
    void send(Method method,
              const QString &path,
              const QList<std::pair<QString, QString>> &query,
              const QByteArray &body,
              std::function<void(const Error &, const QByteArray &)> done);

    Account mAccount;
    QNetworkAccessManager *const mNetwork;
};
} // namespace OpusMC::NextcloudNews
