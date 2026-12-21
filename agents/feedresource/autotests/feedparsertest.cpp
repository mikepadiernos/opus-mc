/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../feedparser.h"

#include <QFile>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using OpusMC::Feeds::discoverFeeds;
using OpusMC::Feeds::parseFeed;

namespace
{
QByteArray fixture(const QString &name)
{
    QFile file(QStringLiteral(FEED_TEST_DATA_DIR) + u'/' + name);
    if (!file.open(QIODevice::ReadOnly)) {
        qFatal("missing fixture %s", qPrintable(name));
    }
    return file.readAll();
}
} // namespace

class FeedParserTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void parsesRss2FeedAndArticle()
    {
        const auto feed = parseFeed(fixture(u"rss2.xml"_s), QUrl(u"https://blog.example.test/feed.xml"_s));
        QVERIFY(feed);
        QCOMPARE(feed->title, u"Opus Test Blog"_s);
        QCOMPARE(feed->link, QUrl(u"https://blog.example.test/"_s));
        QCOMPARE(feed->articles.size(), 3);

        const auto &first = feed->articles.at(0);
        QCOMPARE(first.id, u"tag:blog.example.test,2026:first"_s);
        QCOMPARE(first.title, u"First post"_s);
        QCOMPARE(first.link, QUrl(u"https://blog.example.test/posts/first"_s));
        QCOMPARE(first.author, u"Alice Example"_s);
        QCOMPARE(first.published, QDateTime(QDate(2026, 12, 18), QTime(9, 30), QTimeZone::UTC));
        QVERIFY(first.content.contains(u"<b>content</b>"_s));
        QCOMPARE(first.summary, u"Short summary of the first post."_s);
    }

    void articleIdentityFallsBackToLinkThenHash()
    {
        const auto feed = parseFeed(fixture(u"rss2.xml"_s), QUrl(u"https://blog.example.test/feed.xml"_s));
        QVERIFY(feed);
        QCOMPARE(feed->articles.at(1).id, u"https://blog.example.test/posts/no-guid"_s);

        const QString hashId = feed->articles.at(2).id;
        QVERIFY2(hashId.startsWith(u"hash:"_s), qPrintable(hashId));
        QVERIFY(feed->articles.at(2).link.isEmpty());
        QVERIFY(!feed->articles.at(2).published.isValid());

        // The same text yields the same identity on the next update.
        const auto again = parseFeed(fixture(u"rss2.xml"_s), QUrl(u"https://blog.example.test/feed.xml"_s));
        QCOMPARE(again->articles.at(2).id, hashId);
    }

    void parsesRss1()
    {
        const auto feed = parseFeed(fixture(u"rss1.xml"_s), QUrl(u"https://rdf.example.test/feed"_s));
        QVERIFY(feed);
        QCOMPARE(feed->title, u"Opus Test RDF"_s);
        QCOMPARE(feed->articles.size(), 1);
        QCOMPARE(feed->articles.at(0).id, u"https://rdf.example.test/items/one"_s);
        QCOMPARE(feed->articles.at(0).published, QDateTime(QDate(2026, 12, 17), QTime(8, 0), QTimeZone::UTC));
    }

    void parsesAtomWithRelativeLinks()
    {
        const auto feed = parseFeed(fixture(u"atom.xml"_s), QUrl(u"https://atom.example.test/feed.atom"_s));
        QVERIFY(feed);
        QCOMPARE(feed->title, u"Opus Test Atom"_s);
        QCOMPARE(feed->articles.size(), 1);
        const auto &entry = feed->articles.at(0);
        QCOMPARE(entry.id, u"urn:uuid:5d5c2e4e-6a3b-4c58-9a0e-0a3d3c6f0002"_s);
        QCOMPARE(entry.link, QUrl(u"https://atom.example.test/entries/one"_s));
        QCOMPARE(entry.author, u"Bob Example"_s);
        QCOMPARE(entry.published, QDateTime(QDate(2026, 12, 18), QTime(10, 0), QTimeZone::UTC));
        QCOMPARE(entry.updated, QDateTime(QDate(2026, 12, 19), QTime(11, 0), QTimeZone::UTC));
        QVERIFY(entry.content.contains(u"Atom content."_s));
        QCOMPARE(entry.summary, u"Atom summary."_s);
    }

    void rejectsDocumentsThatAreNotFeeds()
    {
        QVERIFY(!parseFeed(fixture(u"notfeed.html"_s), QUrl(u"https://example.test/"_s)));
        QVERIFY(!parseFeed(QByteArray(), QUrl(u"https://example.test/"_s)));
        QVERIFY(!parseFeed("<rss version=\"2.0\"><channel>", QUrl(u"https://example.test/"_s)));
    }

    void discoversRssAndAtomLinks()
    {
        const QList<QUrl> feeds = discoverFeeds(fixture(u"page.html"_s), QUrl(u"https://blog.example.test/posts/first"_s));
        const QList<QUrl> expected = {
            QUrl(u"https://blog.example.test/feed.xml"_s),
            QUrl(u"https://blog.example.test/atom.xml?a=1&b=2"_s),
        };
        QCOMPARE(feeds, expected);
    }

    void discoversNothingOnAPageWithoutFeeds()
    {
        QVERIFY(discoverFeeds(fixture(u"notfeed.html"_s), QUrl(u"https://example.test/"_s)).isEmpty());
        QVERIFY(discoverFeeds(QByteArray(), QUrl(u"https://example.test/"_s)).isEmpty());
    }
};

QTEST_GUILESS_MAIN(FeedParserTest)
#include "feedparsertest.moc"
