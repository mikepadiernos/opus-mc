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
FetchResult fetchNow(FeedFetcher &fetcher,
                     const QUrl &address,
                     const QByteArray &etag = {},
                     const QByteArray &lastModified = {},
                     const OpusMC::Feeds::Credentials &credentials = {})
{
    std::optional<FetchResult> result;
    fetcher.fetch(address, etag, lastModified, credentials, [&result](const FetchResult &done) {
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

    void sendsCredentialsWithBasicAuthentication()
    {
        TestFeedServer server;
        server.responses.insert(u"/private"_s, {200, "<rss/>", {}});
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, server.url(u"/private"_s), {}, {}, {u"alice"_s, u"s3cr\u00e9t:x"_s});
        QCOMPARE(result.outcome, Outcome::Changed);
        QCOMPARE(server.requests.at(0).value("authorization"), QByteArray("Basic " + QByteArray("alice:s3cr\xc3\xa9t:x").toBase64()));

        // Without credentials, nothing is sent.
        fetchNow(fetcher, server.url(u"/private"_s));
        QVERIFY(!server.requests.at(1).contains("authorization"));
    }

    void credentialsNeedASecureConnection()
    {
        QVERIFY(FeedFetcher::mayCarryCredentials(QUrl(u"https://example.org/feed"_s)));
        QVERIFY(FeedFetcher::mayCarryCredentials(QUrl(u"http://localhost:8080/feed"_s)));
        QVERIFY(FeedFetcher::mayCarryCredentials(QUrl(u"http://127.0.0.1/feed"_s)));
        QVERIFY(FeedFetcher::mayCarryCredentials(QUrl(u"http://[::1]/feed"_s)));
        QVERIFY(!FeedFetcher::mayCarryCredentials(QUrl(u"http://example.org/feed"_s)));
        QVERIFY(!FeedFetcher::mayCarryCredentials(QUrl(u"http://192.168.1.10/feed"_s)));
        QVERIFY(!FeedFetcher::mayCarryCredentials(QUrl(u"ftp://example.org/feed"_s)));

        // Refused before connecting, so the password never leaves the computer.
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, QUrl(u"http://example.invalid/feed"_s), {}, {}, {u"alice"_s, u"secret"_s});
        QCOMPARE(result.outcome, Outcome::Failed);
        QVERIFY2(result.error.contains(u"https://"_s), qPrintable(result.error));
        QVERIFY(!result.authenticationRequired);
    }

    void reportsWhenAPasswordIsNeededOrRefused()
    {
        TestFeedServer server;
        server.responses.insert(u"/private"_s, {401, "no", {{"WWW-Authenticate", "Basic realm=\"feeds\""}}});
        FeedFetcher fetcher;
        const FetchResult anonymous = fetchNow(fetcher, server.url(u"/private"_s));
        QCOMPARE(anonymous.outcome, Outcome::Failed);
        QVERIFY(anonymous.authenticationRequired);
        QVERIFY(anonymous.error.contains(u"needs a user name and password"_s));

        const FetchResult refused = fetchNow(fetcher, server.url(u"/private"_s), {}, {}, {u"alice"_s, u"wrong"_s});
        QCOMPARE(refused.outcome, Outcome::Failed);
        QVERIFY(refused.authenticationRequired);
        QVERIFY(refused.error.contains(u"refused"_s));
    }

    void credentialsDoNotFollowRedirectsToAnotherServer()
    {
        TestFeedServer origin;
        TestFeedServer other;
        other.responses.insert(u"/feed"_s, {200, "<rss/>", {}});
        // Another port is another origin.
        origin.responses.insert(u"/private"_s, {302, {}, {{"Location", other.url(u"/feed"_s).toEncoded()}}});
        FeedFetcher fetcher;
        const FetchResult result = fetchNow(fetcher, origin.url(u"/private"_s), {}, {}, {u"alice"_s, u"secret"_s});
        QCOMPARE(result.outcome, Outcome::Failed);
        QVERIFY(other.requests.isEmpty());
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
