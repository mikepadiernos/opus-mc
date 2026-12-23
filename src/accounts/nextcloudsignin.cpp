/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextcloudsignin.h"

#include <KLocalizedString>

#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QUrlQuery>

#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace KMail::NextcloudSignIn
{
namespace
{
QUrl withPath(QUrl server, const QString &path)
{
    QString base = server.path();
    while (base.endsWith(u'/')) {
        base.chop(1);
    }
    server.setPath(base + path);
    return server;
}

QNetworkRequest request(const QUrl &url)
{
    QNetworkRequest request(url);
    // Nextcloud names the app password after the client asking for it.
    request.setHeader(QNetworkRequest::UserAgentHeader, u"Opus MC"_s);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(60000);
    return request;
}

QNetworkRequest authorized(const QUrl &url, const Credentials &credentials)
{
    QNetworkRequest result = request(url);
    result.setRawHeader("Authorization", "Basic " + (credentials.user + u':' + credentials.appPassword).toUtf8().toBase64());
    result.setRawHeader("OCS-APIRequest", "true");
    result.setRawHeader("Accept", "application/json");
    return result;
}

QString networkError(QNetworkReply *reply)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 401 || status == 403) {
        return i18nc("@info", "The server did not accept the user name and app password. Sign in again to get a new one.");
    }
    if (status == 503) {
        return i18nc("@info", "The server is in maintenance mode. Try again later.");
    }
    if (status >= 300 && status < 400) {
        return i18nc("@info", "The server sent the request elsewhere. Check the server address.");
    }
    if (status > 0) {
        return i18nc("@info %1 is an HTTP status code", "The server answered with an error (%1).", status);
    }
    return i18nc("@info %1 is the network error", "The server could not be reached: %1", reply->errorString());
}
}

QList<Offer> offers(const ServerInfo &info)
{
    const QString notInstalled = i18nc("@info a Nextcloud app", "Not installed on the server");
    const QString later = i18nc("@info a Nextcloud app Opus MC cannot sync yet", "Not supported by Opus MC yet");
    const auto offer = [&](Service service, const QString &name, bool onServer, bool supported) {
        return Offer{service, name, onServer, onServer && supported, !onServer ? notInstalled : supported ? QString() : later};
    };
    return {
        offer(Service::CalendarAndTasks, i18nc("@item Nextcloud service", "Calendar and Tasks"), info.dav, true),
        offer(Service::Contacts, i18nc("@item Nextcloud service", "Contacts"), info.dav, true),
        offer(Service::News, i18nc("@item Nextcloud service", "News"), !info.newsVersion.isEmpty(), true),
        offer(Service::Notes, i18nc("@item Nextcloud service", "Notes"), !info.notesVersion.isEmpty(), false),
        offer(Service::Deck, i18nc("@item Nextcloud service", "Deck"), !info.deckVersion.isEmpty(), false),
    };
}

QString davUrl(const QUrl &server)
{
    return withPath(server, u"/remote.php/dav"_s).toString();
}

QStringList davRemoteUrls(const QUrl &server, const QString &user, bool calendar, bool contacts)
{
    QStringList urls;
    if (calendar) {
        urls.append(user + u"|CalDav|"_s + davUrl(server));
    }
    if (contacts) {
        urls.append(user + u"|CardDav|"_s + davUrl(server));
    }
    return urls;
}

QString davPasswordKey(const QString &url, const QString &protocol, const QString &user)
{
    return url + u',' + protocol + u',' + user;
}

bool SignIn::sameAs(const SignIn &other) const
{
    return isValid() && user == other.user && server.adjusted(QUrl::StripTrailingSlash) == other.server.adjusted(QUrl::StripTrailingSlash);
}

SignIn davSignIn(const QStringList &remoteUrls, const QString &defaultUser)
{
    constexpr auto davPath = "/remote.php/dav"_L1;
    SignIn result;
    for (const QString &entry : remoteUrls) {
        const QStringList parts = entry.split(u'|');
        if (parts.size() != 3) {
            return {};
        }
        const QString user = parts.at(0) == "$default$"_L1 ? defaultUser : parts.at(0);
        QUrl url(parts.at(2));
        QString path = url.path();
        while (path.endsWith(u'/')) {
            path.chop(1);
        }
        if (user.isEmpty() || !url.isValid() || !path.endsWith(davPath)) {
            return {};
        }
        url.setPath(path.chopped(davPath.size()));
        if (result.davPasswordKeys.isEmpty()) {
            result.server = url;
            result.user = user;
        } else if (!result.sameAs({url, user, {}})) {
            return {};
        }
        result.davPasswordKeys.append(davPasswordKey(parts.at(2), parts.at(1), parts.at(0)));
    }
    return result;
}

bool isSecure(const QUrl &server)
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
    // Only a server on this computer may go without TLS.
    if (server.host().compare("localhost"_L1, Qt::CaseInsensitive) == 0) {
        return true;
    }
    const QHostAddress address(server.host());
    return !address.isNull() && address.isLoopback();
}

QUrl normalizedServer(const QString &typed)
{
    QString text = typed.trimmed();
    if (text.isEmpty()) {
        return {};
    }
    if (!text.contains("://"_L1)) {
        text.prepend(u"https://"_s);
    }
    QUrl url(text, QUrl::StrictMode);
    if (!url.isValid() || url.host().isEmpty()) {
        return {};
    }
    QString path = url.path();
    while (path.endsWith(u'/')) {
        path.chop(1);
    }
    url.setPath(path);
    url.setQuery(QString());
    url.setFragment(QString());
    return url;
}

bool parseLoginStart(const QByteArray &json, QUrl &loginPage, QUrl &pollEndpoint, QString &pollToken)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    const QJsonObject poll = root.value(u"poll"_s).toObject();
    loginPage = QUrl(root.value(u"login"_s).toString());
    pollEndpoint = QUrl(poll.value(u"endpoint"_s).toString());
    pollToken = poll.value(u"token"_s).toString();
    return loginPage.isValid() && !loginPage.isRelative() && pollEndpoint.isValid() && !pollEndpoint.isRelative() && !pollToken.isEmpty();
}

bool parseCredentials(const QByteArray &json, Credentials &credentials)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    credentials.server = normalizedServer(root.value(u"server"_s).toString());
    credentials.user = root.value(u"loginName"_s).toString();
    credentials.appPassword = root.value(u"appPassword"_s).toString();
    return credentials.server.isValid() && !credentials.user.isEmpty() && !credentials.appPassword.isEmpty();
}

bool parseCapabilities(const QByteArray &json, ServerInfo &info)
{
    const QJsonObject data = QJsonDocument::fromJson(json).object().value(u"ocs"_s).toObject().value(u"data"_s).toObject();
    if (data.isEmpty()) {
        return false;
    }
    info.version = data.value(u"version"_s).toObject().value(u"string"_s).toString();
    const QJsonObject capabilities = data.value(u"capabilities"_s).toObject();
    // Every Nextcloud server serves CalDAV and CardDAV; the capability says so.
    info.dav = capabilities.contains(u"dav"_s);
    const QJsonObject notes = capabilities.value(u"notes"_s).toObject();
    if (!notes.isEmpty()) {
        QStringList versions;
        const QJsonArray apiVersions = notes.value(u"api_version"_s).toArray();
        for (const QJsonValue &version : apiVersions) {
            versions.append(version.toString());
        }
        info.notesVersion = versions.isEmpty() ? notes.value(u"version"_s).toString() : versions.join(u", "_s);
    }
    const QJsonObject deck = capabilities.value(u"deck"_s).toObject();
    if (!deck.isEmpty()) {
        info.deckVersion = deck.value(u"version"_s).toString();
    }
    return !info.version.isEmpty();
}

LoginFlow::LoginFlow(QNetworkAccessManager *network, QObject *parent)
    : QObject(parent)
    , mNetwork(network)
{
    mPollTimer.setInterval(pollIntervalMs);
    mPollTimer.setSingleShot(true);
    connect(&mPollTimer, &QTimer::timeout, this, &LoginFlow::poll);
    mTimeout.setSingleShot(true);
    mTimeout.setInterval(timeoutMs);
    connect(&mTimeout, &QTimer::timeout, this, [this]() {
        cancel();
        Q_EMIT failed(i18nc("@info", "The sign-in was not finished in time. Start it again."));
    });
}

LoginFlow::~LoginFlow()
{
    cancel();
}

void LoginFlow::setPollInterval(int milliseconds)
{
    mPollTimer.setInterval(milliseconds);
}

void LoginFlow::start(const QUrl &server)
{
    cancel();
    if (!isSecure(server)) {
        Q_EMIT failed(i18nc("@info", "Nextcloud accounts need an https address, so the app password is never sent unencrypted."));
        return;
    }
    mReply = mNetwork->post(request(withPath(server, u"/index.php/login/v2"_s)), QByteArray());
    connect(mReply, &QNetworkReply::finished, this, [this, reply = mReply]() {
        reply->deleteLater();
        mReply = nullptr;
        if (reply->error() != QNetworkReply::NoError) {
            Q_EMIT failed(networkError(reply));
            return;
        }
        QUrl loginPage;
        if (!parseLoginStart(reply->readAll(), loginPage, mPollEndpoint, mPollToken)) {
            Q_EMIT failed(i18nc("@info", "This does not look like a Nextcloud server. Check the address."));
            return;
        }
        if (!isSecure(mPollEndpoint)) {
            Q_EMIT failed(i18nc("@info", "The server asked to finish the sign-in without https, so it was stopped."));
            return;
        }
        Q_EMIT loginPageReady(loginPage);
        mTimeout.start();
        mPollTimer.start();
    });
}

void LoginFlow::cancel()
{
    mPollTimer.stop();
    mTimeout.stop();
    if (mReply) {
        QNetworkReply *reply = mReply;
        mReply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void LoginFlow::poll()
{
    QNetworkRequest pollRequest = request(mPollEndpoint);
    pollRequest.setHeader(QNetworkRequest::ContentTypeHeader, u"application/x-www-form-urlencoded"_s);
    QUrlQuery body;
    body.addQueryItem(u"token"_s, mPollToken);
    mReply = mNetwork->post(pollRequest, body.toString(QUrl::FullyEncoded).toUtf8());
    connect(mReply, &QNetworkReply::finished, this, [this, reply = mReply]() {
        reply->deleteLater();
        mReply = nullptr;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 404) {
            // Not signed in yet.
            mPollTimer.start();
            return;
        }
        if (reply->error() != QNetworkReply::NoError) {
            cancel();
            Q_EMIT failed(networkError(reply));
            return;
        }
        Credentials credentials;
        if (!parseCredentials(reply->readAll(), credentials)) {
            cancel();
            Q_EMIT failed(i18nc("@info", "The server's answer to the sign-in could not be read."));
            return;
        }
        if (!isSecure(credentials.server)) {
            cancel();
            Q_EMIT failed(i18nc("@info", "The server named an address without https, so the app password was not kept."));
            return;
        }
        cancel();
        Q_EMIT succeeded(credentials);
    });
}

void checkServer(QNetworkAccessManager *network,
                 const Credentials &credentials,
                 QObject *context,
                 std::function<void(const QString &error, const ServerInfo &info)> done)
{
    if (!isSecure(credentials.server)) {
        done(i18nc("@info", "Nextcloud accounts need an https address, so the app password is never sent unencrypted."), {});
        return;
    }
    QUrl capabilitiesUrl = withPath(credentials.server, u"/ocs/v2.php/cloud/capabilities"_s);
    capabilitiesUrl.setQuery(u"format=json"_s);
    QNetworkReply *reply = network->get(authorized(capabilitiesUrl, credentials));
    QObject::connect(reply, &QNetworkReply::finished, context, [network, credentials, context, reply, done]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            done(networkError(reply), {});
            return;
        }
        auto info = std::make_shared<ServerInfo>();
        if (!parseCapabilities(reply->readAll(), *info)) {
            done(i18nc("@info", "The server's capabilities could not be read. Check that it is a Nextcloud server."), {});
            return;
        }
        // News publishes no capability; its API says whether it is there.
        QNetworkReply *news = network->get(authorized(withPath(credentials.server, u"/index.php/apps/news/api/v1-3/version"_s), credentials));
        QObject::connect(news, &QNetworkReply::finished, context, [news, info, done]() {
            news->deleteLater();
            if (news->error() == QNetworkReply::NoError) {
                info->newsVersion = QJsonDocument::fromJson(news->readAll()).object().value(u"version"_s).toString();
            }
            done(QString(), *info);
        });
    });
}

void revokeAppPassword(QNetworkAccessManager *network, const Credentials &credentials, QObject *context, std::function<void(const QString &error)> done)
{
    if (!isSecure(credentials.server)) {
        done(i18nc("@info", "Nextcloud accounts need an https address, so the app password is never sent unencrypted."));
        return;
    }
    QNetworkReply *reply = network->deleteResource(authorized(withPath(credentials.server, u"/ocs/v2.php/core/apppassword"_s), credentials));
    QObject::connect(reply, &QNetworkReply::finished, context, [reply, done]() {
        reply->deleteLater();
        done(reply->error() == QNetworkReply::NoError ? QString() : networkError(reply));
    });
}
}

#include "moc_nextcloudsignin.cpp"
