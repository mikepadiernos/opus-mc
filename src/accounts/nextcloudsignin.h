/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

/**
 * Signing in to a Nextcloud server once for every service (#374): Login Flow
 * v2 in the browser for an app password, then a check of what the server
 * offers. Nothing here creates accounts or stores the password; the Accounts
 * window does that once the user confirms.
 */
namespace KMail::NextcloudSignIn
{
/** What Login Flow v2 hands back: the server to use, the user, and an app password for Opus MC. */
struct Credentials {
    QUrl server;
    QString user;
    QString appPassword;
};

/** The services a server offers that Opus MC can use, from its capabilities. */
struct ServerInfo {
    /** The Nextcloud version, such as "31.0.4". */
    QString version;
    /** CalDAV and CardDAV, which every Nextcloud server has: Calendar, Tasks, and Contacts. */
    bool dav = false;
    /** The News app, with its version, or empty when it is not installed. */
    QString newsVersion;
    /** The Notes app's API versions, or empty. */
    QString notesVersion;
    /** The Deck app's version, or empty. */
    QString deckVersion;
};

/** A service of a Nextcloud account that Opus MC can set up. */
enum class Service {
    /** Calendars and task lists, through CalDAV. */
    CalendarAndTasks,
    /** Address books, through CardDAV. */
    Contacts,
    News,
    Notes,
    Deck,
};

/** How a server's service is offered when the account is added. */
struct Offer {
    Service service;
    QString name;
    /** The server has it. */
    bool onServer = false;
    /** Opus MC can sync it now; the others are listed for what is coming. */
    bool supported = false;
    /** Why it cannot be chosen, when it cannot. */
    QString note;
};

/** Returns every service with whether @p info's server has it and whether Opus MC can use it yet. */
[[nodiscard]] QList<Offer> offers(const ServerInfo &info);

/** Returns the CalDAV and CardDAV address of @p server, as KDE's DAV resource's Nextcloud profile has it. */
[[nodiscard]] QString davUrl(const QUrl &server);

/**
 * Returns the DAV resource's remote URL entries for @p user on @p server:
 * "user|CalDav|url" and "user|CardDav|url", for the services chosen.
 */
[[nodiscard]] QStringList davRemoteUrls(const QUrl &server, const QString &user, bool calendar, bool contacts);

/** Returns the keychain key under which the DAV resource looks for the password of @p user at @p url for @p protocol ("CalDav" or "CardDav"). */
[[nodiscard]] QString davPasswordKey(const QString &url, const QString &protocol, const QString &user);

/** A Nextcloud sign-in an account uses: the server and the user, without the password. */
struct SignIn {
    QUrl server;
    QString user;
    /** The DAV resource's "url,protocol,user" keychain keys, for a DAV account. */
    QStringList davPasswordKeys;

    [[nodiscard]] bool isValid() const
    {
        return server.isValid() && !user.isEmpty();
    }
    /** Returns whether @p other signs in as the same user on the same server, ignoring a trailing slash. */
    [[nodiscard]] bool sameAs(const SignIn &other) const;
};

/**
 * Returns the Nextcloud sign-in of a DAV account from its remote URL entries
 * ("user|protocol|url"), or an invalid one unless every entry is a Nextcloud
 * DAV address (ending in /remote.php/dav) for the same user and server. A
 * "$default$" user is @p defaultUser.
 */
[[nodiscard]] SignIn davSignIn(const QStringList &remoteUrls, const QString &defaultUser);

/**
 * Revokes @p credentials' app password on its server, so it no longer works
 * anywhere. Calls @p done with an empty message on success, or the reason it
 * failed, such as being offline.
 */
void revokeAppPassword(QNetworkAccessManager *network, const Credentials &credentials, QObject *context, std::function<void(const QString &error)> done);

/** Returns whether @p server is https, or http on this computer, so a password may be sent to it. */
[[nodiscard]] bool isSecure(const QUrl &server);

/** Returns the server address a user typed, such as "cloud.example.org", with https added and any trailing slash removed. */
[[nodiscard]] QUrl normalizedServer(const QString &typed);

/** Reads the answer to starting Login Flow v2: the page to open and where to poll. Returns false when it is not one. */
bool parseLoginStart(const QByteArray &json, QUrl &loginPage, QUrl &pollEndpoint, QString &pollToken);

/** Reads the answer to a successful poll. Returns false when it is not one. */
bool parseCredentials(const QByteArray &json, Credentials &credentials);

/** Reads the OCS capabilities answer. Returns false when it is not one. */
bool parseCapabilities(const QByteArray &json, ServerInfo &info);

/**
 * Login Flow v2: starts a sign-in on @p server, reports the page to open in
 * the browser, and polls until the user grants access, gives up, or 20 minutes
 * pass, as Nextcloud allows.
 */
class LoginFlow : public QObject
{
    Q_OBJECT
public:
    explicit LoginFlow(QNetworkAccessManager *network, QObject *parent = nullptr);
    ~LoginFlow() override;

    /** How often the server is asked whether the user signed in. */
    static constexpr int pollIntervalMs = 2000;
    /** How long Nextcloud keeps a sign-in open. */
    static constexpr int timeoutMs = 20 * 60 * 1000;

    void start(const QUrl &server);
    void cancel();
    /** For tests: polls this often instead. */
    void setPollInterval(int milliseconds);

Q_SIGNALS:
    /** Open @p page in the browser; the user signs in and grants access there. */
    void loginPageReady(const QUrl &page);
    void succeeded(const KMail::NextcloudSignIn::Credentials &credentials);
    void failed(const QString &message);

private:
    void poll();

    QNetworkAccessManager *const mNetwork;
    QTimer mPollTimer;
    QTimer mTimeout;
    QUrl mPollEndpoint;
    QString mPollToken;
    QNetworkReply *mReply = nullptr;
};

/**
 * Checks @p credentials' server: its version and services from the
 * capabilities, and whether the News app answers. Calls @p done with an empty
 * message on success, or the reason it failed, such as rejected credentials.
 */
void checkServer(QNetworkAccessManager *network,
                 const Credentials &credentials,
                 QObject *context,
                 std::function<void(const QString &error, const ServerInfo &info)> done);
}
