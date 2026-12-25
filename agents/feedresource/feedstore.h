/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace OpusMC::Feeds
{
/** Update state of one feed, shown to the user and used for conditional requests. */
struct FeedStatus {
    /** Last successful update in UTC; invalid before the first one. */
    QDateTime lastUpdate;
    /** Failed updates since the last successful one. */
    int errorCount = 0;
    /** Message of the most recent failure; empty after a success. */
    QString lastError;
    /** Validators from the last response, sent back as If-None-Match and If-Modified-Since. */
    QByteArray etag;
    QByteArray lastModified;
    /** The website the feed belongs to, from its last update; may be empty. */
    QUrl site;

    bool operator==(const FeedStatus &) const = default;
};

/** How a feed lists its articles; the default follows the News View menu. */
enum class FeedOrder {
    Default,
    NewestFirst,
    OldestFirst,
};

/** One subscribed feed. */
/**
 * Per-feed choices (roadmap M04 item 5). They apply to the next updates; articles
 * already stored keep their state. The order applies at once.
 */
struct FeedSettings {
    /** Whether the feed is downloaded; a paused feed keeps its articles. */
    bool updates = true;
    /** Whether an article that changes becomes unread again. */
    bool updatedBecomesUnread = false;
    /** New articles older than this many days arrive read; 0 for none. */
    int markReadAfterDays = 0;
    /** Words that mark a new article read and filtered when its title, text, or address contains one, ignoring case. */
    QStringList filters;
    FeedOrder order = FeedOrder::Default;
    /** Whether the article's web page is downloaded and shown instead of the feed's text (#460). */
    bool fullText = false;

    bool operator==(const FeedSettings &) const = default;

    /** The settings as JSON, leaving out the defaults. */
    [[nodiscard]] QJsonObject toJson() const;
    [[nodiscard]] static FeedSettings fromJson(const QJsonObject &object);
};

struct Subscription {
    QUrl address;
    QString title;
    /** Folder name, or empty for a feed at the top level. */
    QString folder;
    FeedStatus status;
    /** User name for a protected feed, or empty. Its password is only in the system keychain. */
    QString user;
    FeedSettings settings;
};

/**
 * The local list of feeds and folders, kept in a JSON file.
 *
 * Folders are one level deep, as in Nextcloud News; a feed is either at the
 * top level or in one folder. Feed addresses are unique. Every change is
 * validated first, so a rejected change leaves the list as it was.
 */
class FeedStore
{
public:
    /** Creates a store backed by @p path; call load() before use. */
    explicit FeedStore(const QString &path);

    /**
     * Reads the file. A missing file is an empty list.
     * @return false when the file exists but cannot be read or parsed; the
     *         store is then empty and save() would overwrite the file.
     */
    bool load();

    /** Writes the file atomically, creating its directory. @return false on failure. */
    [[nodiscard]] bool save() const;

    [[nodiscard]] QStringList folders() const;
    [[nodiscard]] const QList<Subscription> &subscriptions() const;
    /** Returns the subscription for @p address, or nullptr. */
    [[nodiscard]] const Subscription *find(const QUrl &address) const;

    /** Adds an empty folder. @return false when @p name is empty or already used. */
    bool addFolder(const QString &name);
    /** Renames a folder and moves its feeds with it. @return false when @p from is unknown or @p to is empty or used. */
    bool renameFolder(const QString &from, const QString &to);
    /** Removes a folder and the feeds in it. @return false when @p name is unknown. */
    bool removeFolder(const QString &name);

    /**
     * Subscribes to @p address in @p folder (empty for the top level).
     * @return false when the address is invalid or already subscribed, or the folder is unknown.
     */
    bool addSubscription(const QUrl &address, const QString &title, const QString &folder);
    /** @return false when @p address is not subscribed. */
    bool renameSubscription(const QUrl &address, const QString &title);
    /** Moves a feed to @p folder (empty for the top level). @return false when the feed or folder is unknown. */
    bool moveSubscription(const QUrl &address, const QString &folder);
    /** @return false when @p address is not subscribed. */
    bool removeSubscription(const QUrl &address);
    /** @return false when @p address is not subscribed. */
    bool setStatus(const QUrl &address, const FeedStatus &status);
    /** Sets the user name of a protected feed; empty for none. @return false when @p address is not subscribed. */
    bool setUser(const QUrl &address, const QString &user);
    /** @return false when @p address is not subscribed. */
    bool setSettings(const QUrl &address, const FeedSettings &settings);

private:
    Subscription *findMutable(const QUrl &address);

    QString mPath;
    QStringList mFolders;
    QList<Subscription> mSubscriptions;
};
}
