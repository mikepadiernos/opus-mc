/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;

namespace OpusMC::Feeds
{
/** Outcome of one feed download. */
struct FetchResult {
    enum class Outcome {
        /** The server sent a document; see body. */
        Changed,
        /** The server answered 304: nothing changed since the validators. */
        NotModified,
        /** The download failed; see error. */
        Failed,
    };
    Outcome outcome = Outcome::Failed;
    QByteArray body;
    /** Validators to send next time; empty when the server sent none. */
    QByteArray etag;
    QByteArray lastModified;
    /** Address after redirects; links in the document resolve against it. */
    QUrl finalAddress;
    /** User-facing reason for a failure. */
    QString error;
    /** The server asked for a user name and password (HTTP 401), or refused the ones sent. */
    bool authenticationRequired = false;
};

/** A user name and password for a protected feed; empty when the feed needs none. */
struct Credentials {
    QString user;
    QString password;
    [[nodiscard]] bool isEmpty() const
    {
        return user.isEmpty();
    }
};

/**
 * Downloads feeds with conditional requests, so an unchanged feed costs one
 * short 304 response.
 *
 * Redirects are followed only when they do not downgrade from HTTPS to HTTP.
 */
class FeedFetcher : public QObject
{
    Q_OBJECT
public:
    explicit FeedFetcher(QObject *parent = nullptr);
    ~FeedFetcher() override;

    /** Seconds without network progress before a download fails. */
    static constexpr int timeoutSeconds = 30;

    /**
     * Downloads @p address, sending @p etag and @p lastModified as
     * If-None-Match and If-Modified-Since when they are not empty, and calls
     * @p done once with the result. Several downloads may run at once.
     */
    void fetch(const QUrl &address, const QByteArray &etag, const QByteArray &lastModified, std::function<void(const FetchResult &)> done);

    /**
     * As fetch() above, and sends @p credentials with HTTP Basic
     * authentication when they are not empty. They are only sent where
     * mayCarryCredentials() allows; elsewhere the download fails without
     * connecting. Redirects are then followed only to the same origin.
     */
    void fetch(const QUrl &address,
               const QByteArray &etag,
               const QByteArray &lastModified,
               const Credentials &credentials,
               std::function<void(const FetchResult &)> done);

    /**
     * Returns whether a password may be sent to @p address: over HTTPS, or
     * over HTTP to this computer only.
     */
    [[nodiscard]] static bool mayCarryCredentials(const QUrl &address);

private:
    QNetworkAccessManager *const mNetwork;
};
}
