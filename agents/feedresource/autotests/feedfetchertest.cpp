/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../feedfetcher.h"
#include "testfeedserver.h"

#include <QTest>

#include <optional>

using namespace Qt::Literals::StringLiterals;
using OpusMC::Feeds::FeedFetcher;
using OpusMC::Feeds::FetchResult;
using Outcome = OpusMC::Feeds::FetchResult::Outcome;

namespace
{
FetchResult fetchNow(FeedFetcher &fetcher, const QUrl &address, const QByteArray &etag = {}, const QByteArray &lastModified = {})
{
    std::optional<FetchResult> result;
    fetcher.fetch(address, etag, lastModified, [&result](const FetchResult &done) {
        result = done;
    });
    if (!QTest::qWaitFor([&result]() {
            return result.has_value();
        })) {
        qFatal("fetch did not finish");
    }
    return *result;
}
} // namespace

class FeedFetcherTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void downloadsAndReturnsValidators()
    {
        TestFeedServer server;
        server.responses.insert(u"/feed"_s, {200, "<rss/>", {{"ETag", "\"v1\""}, {"Last-Modified", "Sun, 20 Dec 2026 10:00:00 GMT"}}});
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, server.url(u"/feed"_s));
        QCOMPARE(result.outcome, Outcome::Changed);
        QCOMPARE(result.body, QByteArray("<rss/>"));
        QCOMPARE(result.etag, QByteArray("\"v1\""));
        QCOMPARE(result.lastModified, QByteArray("Sun, 20 Dec 2026 10:00:00 GMT"));
        QCOMPARE(result.finalAddress, server.url(u"/feed"_s));
        QVERIFY(!server.requests.at(0).contains("if-none-match"));
    }

    void sendsValidatorsAndRecognizesNotModified()
    {
        TestFeedServer server;
        server.responses.insert(u"/feed"_s, {304, {}, {{"ETag", "\"v1\""}}});
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, server.url(u"/feed"_s), "\"v1\"", "Sun, 20 Dec 2026 10:00:00 GMT");
        QCOMPARE(result.outcome, Outcome::NotModified);
        QCOMPARE(server.requests.at(0).value("if-none-match"), QByteArray("\"v1\""));
        QCOMPARE(server.requests.at(0).value("if-modified-since"), QByteArray("Sun, 20 Dec 2026 10:00:00 GMT"));
    }

    void followsRedirects()
    {
        TestFeedServer server;
        server.responses.insert(u"/old"_s, {301, {}, {{"Location", server.url(u"/new"_s).toEncoded()}}});
        server.responses.insert(u"/new"_s, {200, "<feed/>", {}});
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, server.url(u"/old"_s));
        QCOMPARE(result.outcome, Outcome::Changed);
        QCOMPARE(result.finalAddress, server.url(u"/new"_s));
    }

    void reportsServerErrors()
    {
        TestFeedServer server;
        server.responses.insert(u"/broken"_s, {500, "boom", {}});
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, server.url(u"/broken"_s));
        QCOMPARE(result.outcome, Outcome::Failed);
        QVERIFY2(result.error.contains(u"500"_s), qPrintable(result.error));
        QVERIFY(result.body.isEmpty());
    }

    void reportsUnreachableServers()
    {
        quint16 port = 0;
        {
            TestFeedServer closed;
            port = closed.serverPort();
        }
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, QUrl(u"http://127.0.0.1:%1/feed"_s.arg(port)));
        QCOMPARE(result.outcome, Outcome::Failed);
        QVERIFY(!result.error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(FeedFetcherTest)
#include "feedfetchertest.moc"
