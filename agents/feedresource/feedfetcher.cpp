/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "feedfetcher.h"

#include <KLocalizedString>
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

void FeedFetcher::fetch(const QUrl &address, const QByteArray &etag, const QByteArray &lastModified, std::function<void(const FetchResult &)> done)
{
    QNetworkRequest request(address);
    request.setRawHeader("Accept", "application/rss+xml, application/atom+xml, application/rdf+xml, application/xml;q=0.9, text/xml;q=0.9, */*;q=0.5");
    if (!etag.isEmpty()) {
        request.setRawHeader("If-None-Match", etag);
    }
    if (!lastModified.isEmpty()) {
        request.setRawHeader("If-Modified-Since", lastModified);
    }
    QNetworkReply *reply = mNetwork->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, done = std::move(done)]() {
        reply->deleteLater();
        FetchResult result;
        result.finalAddress = reply->url();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (status == 304) {
            result.outcome = FetchResult::Outcome::NotModified;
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
