/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "feedfetcher.h"

#include <KLocalizedString>
#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace OpusMC::Feeds
{
FeedFetcher::FeedFetcher(QObject *parent)
    : QObject(parent)
    , mNetwork(new QNetworkAccessManager(this))
{
    mNetwork->setRedirectPolicy(QNetworkRequest::NoLessSafeRedirectPolicy);
    mNetwork->setTransferTimeout(timeoutSeconds * 1000);
}

FeedFetcher::~FeedFetcher() = default;

bool FeedFetcher::mayCarryCredentials(const QUrl &address)
{
    if (address.scheme() == QLatin1StringView("https")) {
        return true;
    }
    if (address.scheme() != QLatin1StringView("http")) {
        return false;
    }
    const QString host = address.host();
    return host == QLatin1StringView("localhost") || QHostAddress(host).isLoopback();
}

void FeedFetcher::fetch(const QUrl &address, const QByteArray &etag, const QByteArray &lastModified, std::function<void(const FetchResult &)> done)
{
    fetch(address, etag, lastModified, Credentials(), std::move(done));
}

void FeedFetcher::fetch(const QUrl &address,
                        const QByteArray &etag,
                        const QByteArray &lastModified,
                        const Credentials &credentials,
                        std::function<void(const FetchResult &)> done)
{
    if (!credentials.isEmpty() && !mayCarryCredentials(address)) {
        FetchResult refused;
        refused.finalAddress = address;
        refused.error =
            i18nc("@info feed download error", "A user name and password are only sent over a secure connection. Use an address that starts with https://.");
        done(refused);
        return;
    }
    QNetworkRequest request(address);
    const bool authenticated = !credentials.isEmpty();
    if (authenticated) {
        request.setRawHeader("Authorization", "Basic " + (credentials.user + u':' + credentials.password).toUtf8().toBase64());
        // Never let a redirect carry the password to another server.
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::SameOriginRedirectPolicy);
    }
    request.setRawHeader("Accept", "application/rss+xml, application/atom+xml, application/rdf+xml, application/xml;q=0.9, text/xml;q=0.9, */*;q=0.5");
    if (!etag.isEmpty()) {
        request.setRawHeader("If-None-Match", etag);
    }
    if (!lastModified.isEmpty()) {
        request.setRawHeader("If-Modified-Since", lastModified);
    }
    QNetworkReply *reply = mNetwork->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, authenticated, done = std::move(done)]() {
        reply->deleteLater();
        FetchResult result;
        result.finalAddress = reply->url();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 304) {
            result.outcome = FetchResult::Outcome::NotModified;
        } else if (status == 401 || reply->error() == QNetworkReply::AuthenticationRequiredError) {
            result.authenticationRequired = true;
            result.error = authenticated ? i18nc("@info feed download error", "The server refused the user name or password.")
                                         : i18nc("@info feed download error", "This feed needs a user name and password.");
        } else if (reply->error() != QNetworkReply::NoError) {
            result.error = status >= 400 ? i18nc("@info feed download error", "The server answered with HTTP status %1.", status) : reply->errorString();
        } else {
            result.outcome = FetchResult::Outcome::Changed;
            result.body = reply->readAll();
        }
        if (result.outcome != FetchResult::Outcome::Failed) {
            result.etag = reply->rawHeader("ETag");
            result.lastModified = reply->rawHeader("Last-Modified");
        }
        done(result);
    });
}
}

#include "moc_feedfetcher.cpp"
