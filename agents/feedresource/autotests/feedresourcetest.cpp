/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../articlesync.h"
#include "../feedattribute.h"
#include "testfeedserver.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AttributeFactory>
#include <Akonadi/CollectionCreateJob>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <akonadi/qtest_akonadi.h>

#include <QRegularExpression>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::Feeds;

namespace
{
const QByteArray seenFlag("\\SEEN");
const QByteArray starredFlag("\\FLAGGED");
constexpr int timeoutMs = 30000;

QByteArray rss(const QList<std::pair<QByteArray, QByteArray>> &items)
{
    QByteArray body = "<?xml version=\"1.0\"?><rss version=\"2.0\"><channel><title>Test Blog</title><link>https://blog.example.test/</link>";
    for (const auto &[guid, title] : items) {
        body += "<item><guid isPermaLink=\"false\">" + guid + "</guid><title>" + title + "</title><description>About " + title + "</description></item>";
    }
    return body + "</channel></rss>";
}
} // namespace

class FeedResourceTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
        // The article MIME type must be known to the shared MIME database.
        QTest::failOnWarning(QRegularExpression(u"Invalid mimetype"_s));
        Akonadi::AttributeFactory::registerAttribute<FeedAttribute>();
        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_opusmc_feed_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();
        mInstance.synchronizeCollectionTree();
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"opus-mc-local-feeds"_s).isValid(), timeoutMs);
        mRoot = collection(u"opus-mc-local-feeds"_s);
        QCOMPARE(mRoot.name(), u"Local Feeds"_s);
        // Views filtered to articles still show the root and folders.
        QVERIFY(mRoot.contentMimeTypes().contains(articleMimeType));
    }

    void subscribingDownloadsArticles()
    {
        mServer.responses.insert(u"/blog"_s, {200, rss({{"a", "First"}, {"b", "Second"}}), {{"ETag", "\"v1\""}}});
        const QUrl address = mServer.url(u"/blog"_s);
        {
            auto job = subscribe(mRoot, u"Blog"_s, address);
            AKVERIFYEXEC(job);
        }

        QTRY_COMPARE_WITH_TIMEOUT(articles(address).size(), 2, timeoutMs);
        const auto first = article(address, u"a"_s);
        QCOMPARE(decodeArticle(first.payload<QByteArray>())->title, u"First"_s);
        QVERIFY(first.flags().isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(status(address).lastUpdate.isValid(), timeoutMs);
        QCOMPARE(status(address).errorCount, 0);
        // A name the client chose is kept.
        QCOMPARE(collection(address.toString()).name(), u"Blog"_s);
    }

    void oldReadArticlesArePurged()
    {
        QList<std::pair<QByteArray, QByteArray>> many;
        for (int i = 0; i < defaultKeepReadArticles + 5; ++i) {
            many.append({"m" + QByteArray::number(i), "Many " + QByteArray::number(i)});
        }
        mServer.responses.insert(u"/many"_s, {200, rss(many), {}});
        const QUrl address = mServer.url(u"/many"_s);
        {
            auto job = subscribe(mRoot, u"Many"_s, address);
            AKVERIFYEXEC(job);
        }
        QTRY_COMPARE_WITH_TIMEOUT(articles(address).size(), defaultKeepReadArticles + 5, timeoutMs);

        Akonadi::Item::List read = articles(address);
        for (Akonadi::Item &item : read) {
            item.setFlag(seenFlag);
        }
        auto modify = new Akonadi::ItemModifyJob(read, this);
        modify->setIgnorePayload(true);
        AKVERIFYEXEC(modify);

        // The feed now lists only a new article: the oldest read ones beyond the limit go.
        mServer.responses.insert(u"/many"_s, {200, rss({{"new", "New"}}), {}});
        Akonadi::AgentManager::self()->synchronizeCollection(collection(address.toString()));
        QTRY_COMPARE_WITH_TIMEOUT(articles(address).size(), defaultKeepReadArticles + 1, timeoutMs);
        // The new article is unread and kept.
        QVERIFY(article(address, u"new"_s).flags().isEmpty());
    }

    void feedsSubscribedByAddressTakeTheFeedTitle()
    {
        const QByteArray body = rss({{"t", "Titled"}});
        mServer.responses.insert(u"/titled"_s, {200, body, {}});
        mServer.responses.insert(u"/titled-again"_s, {200, body, {}});
        const QUrl first = mServer.url(u"/titled"_s);
        const QUrl second = mServer.url(u"/titled-again"_s);
        {
            auto job = subscribe(mRoot, first.toString(), first);
            AKVERIFYEXEC(job);
        }
        QTRY_COMPARE_WITH_TIMEOUT(collection(first.toString()).name(), u"Test Blog"_s, timeoutMs);
        // The feed's website comes with it.
        QCOMPARE(status(first).site, QUrl(u"https://blog.example.test/"_s));
        {
            auto job = subscribe(mRoot, second.toString(), second);
            AKVERIFYEXEC(job);
        }
        QTRY_COMPARE_WITH_TIMEOUT(collection(second.toString()).name(), u"Test Blog (2)"_s, timeoutMs);

        // Later updates leave the name alone.
        Akonadi::AgentManager::self()->synchronizeCollection(collection(first.toString()));
        QTest::qWait(500);
        QCOMPARE(collection(first.toString()).name(), u"Test Blog"_s);
    }

    void updatesKeepReadAndStarredState()
    {
        const QUrl address = mServer.url(u"/blog"_s);
        Akonadi::Item first = article(address, u"a"_s);
        first.setFlags({seenFlag, starredFlag});
        auto modify = new Akonadi::ItemModifyJob(first, this);
        AKVERIFYEXEC(modify);

        mServer.responses.insert(u"/blog"_s, {200, rss({{"a", "First, corrected"}, {"b", "Second"}, {"c", "Third"}}), {{"ETag", "\"v2\""}}});
        const qsizetype requestsBefore = mServer.requests.size();
        Akonadi::AgentManager::self()->synchronizeCollection(collection(address.toString()));

        QTRY_COMPARE_WITH_TIMEOUT(articles(address).size(), 3, timeoutMs);
        QTRY_COMPARE_WITH_TIMEOUT(decodeArticle(article(address, u"a"_s).payload<QByteArray>())->title, u"First, corrected"_s, timeoutMs);
        const auto updated = article(address, u"a"_s);
        QCOMPARE(updated.id(), first.id());
        QVERIFY(updated.flags().contains(seenFlag));
        QVERIFY(updated.flags().contains(starredFlag));
        QVERIFY(article(address, u"c"_s).flags().isEmpty());
        QCOMPARE(mServer.requests.at(requestsBefore).value("if-none-match"), QByteArray("\"v1\""));
    }

    void unchangedFeedsKeepTheirArticles()
    {
        const QUrl address = mServer.url(u"/blog"_s);
        mServer.responses.insert(u"/blog"_s, {304, {}, {}});
        const qsizetype requestsBefore = mServer.requests.size();
        Akonadi::AgentManager::self()->synchronizeCollection(collection(address.toString()));
        QTRY_VERIFY_WITH_TIMEOUT(mServer.requests.size() > requestsBefore, timeoutMs);
        QCOMPARE(mServer.requests.at(requestsBefore).value("if-none-match"), QByteArray("\"v2\""));
        QTest::qWait(500);
        QCOMPARE(articles(address).size(), 3);
        QCOMPARE(status(address).errorCount, 0);
    }

    void failingFeedsRecordTheError()
    {
        mServer.responses.insert(u"/broken"_s, {500, "boom", {}});
        const QUrl address = mServer.url(u"/broken"_s);
        {
            auto job = subscribe(mRoot, u"Broken"_s, address);
            AKVERIFYEXEC(job);
        }
        QTRY_COMPARE_WITH_TIMEOUT(status(address).errorCount, 1, timeoutMs);
        QVERIFY2(status(address).lastError.contains(u"500"_s), qPrintable(status(address).lastError));
        QVERIFY(articles(address).isEmpty());

        mServer.responses.insert(u"/notfeed"_s, {200, "<html><body>Not a feed</body></html>", {}});
        const QUrl page = mServer.url(u"/notfeed"_s);
        {
            auto job = subscribe(mRoot, u"Page"_s, page);
            AKVERIFYEXEC(job);
        }
        QTRY_COMPARE_WITH_TIMEOUT(status(page).errorCount, 1, timeoutMs);
        QVERIFY(!status(page).lastError.isEmpty());
    }

    void foldersHoldFeedsButNotFolders()
    {
        Akonadi::Collection folder;
        folder.setParentCollection(mRoot);
        folder.setName(u"Tech"_s);
        auto createFolder = new Akonadi::CollectionCreateJob(folder, this);
        AKVERIFYEXEC(createFolder);
        // The resource assigns the remote id when it processes the change.
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"folder:Tech"_s).isValid(), timeoutMs);
        const Akonadi::Collection tech = collection(u"folder:Tech"_s);
        QVERIFY(tech.contentMimeTypes().contains(articleMimeType));
        QVERIFY(tech.contentMimeTypes().contains(Akonadi::Collection::mimeType()));

        mServer.responses.insert(u"/tech"_s, {200, rss({{"t", "Tech post"}}), {}});
        {
            auto job = subscribe(tech, u"Tech Blog"_s, mServer.url(u"/tech"_s));
            AKVERIFYEXEC(job);
        }
        QTRY_COMPARE_WITH_TIMEOUT(articles(mServer.url(u"/tech"_s)).size(), 1, timeoutMs);

        Akonadi::Collection nested;
        nested.setParentCollection(tech);
        nested.setName(u"Nested"_s);
        const Akonadi::Collection::Id nestedId = createdId(new Akonadi::CollectionCreateJob(nested, this));
        QVERIFY(nestedId > 0);
        // A folder inside a folder is undone by the resource.
        QTRY_VERIFY_WITH_TIMEOUT(!exists(nestedId), timeoutMs);
    }

    void invalidSubscriptionsAreUndone()
    {
        for (const QUrl &address : {QUrl(u"file:///etc/hosts"_s), mServer.url(u"/blog"_s)}) {
            const Akonadi::Collection::Id id = createdId(subscribe(mRoot, u"Rejected"_s, address));
            QVERIFY(id > 0);
            QTRY_VERIFY_WITH_TIMEOUT(!exists(id), timeoutMs);
        }
        // The existing subscription to the same address is untouched.
        QCOMPARE(articles(mServer.url(u"/blog"_s)).size(), 3);
    }

    void fullTextIsDownloadedForFeedsThatAskForIt()
    {
        const QUrl address = mServer.url(u"/full"_s);
        const QUrl page = mServer.url(u"/full/page"_s);
        const QByteArray paragraph = QByteArray("The whole article, which the feed only summarises. ").repeated(6);
        mServer.responses.insert(u"/full"_s,
                                 {200,
                                  "<?xml version=\"1.0\"?><rss version=\"2.0\"><channel><title>Full</title><item><guid isPermaLink=\"false\">f1</guid>"
                                  "<title>Long read</title><link>"
                                      + page.toString().toUtf8() + "</link><description>Short summary</description></item></channel></rss>",
                                  {}});
        mServer.responses.insert(u"/full/page"_s,
                                 {200,
                                  "<html><body><nav>Site menu</nav><article><p>" + paragraph + "</p><p><img src=\"/picture.png\"></p></article></body></html>",
                                  {{"Content-Type", "text/html; charset=utf-8"}}});
        Akonadi::Collection feed;
        feed.setParentCollection(mRoot);
        feed.setName(u"Full"_s);
        FeedSettings settings;
        settings.fullText = true;
        feed.addAttribute(new FeedAttribute(address, {}, {}, settings));
        auto create = new Akonadi::CollectionCreateJob(feed, this);
        AKVERIFYEXEC(create);

        const auto fullText = [this, address]() {
            const Akonadi::Item item = article(address, u"f1"_s);
            const auto decoded = item.hasPayload<QByteArray>() ? decodeArticle(item.payload<QByteArray>()) : std::nullopt;
            return decoded ? decoded->fullText : QString();
        };
        QTRY_VERIFY_WITH_TIMEOUT(!fullText().isEmpty(), timeoutMs);
        QVERIFY(fullText().contains(u"The whole article"_s));
        QVERIFY(!fullText().contains(u"Site menu"_s));
        QVERIFY(fullText().contains(mServer.url(u"/picture.png"_s).toString()));

        // Kept by later updates, which download the page no more.
        qsizetype pageRequests = 0;
        for (const auto &request : std::as_const(mServer.requests)) {
            pageRequests += request.value("path") == "/full/page" ? 1 : 0;
        }
        Akonadi::AgentManager::self()->synchronizeCollection(collection(address.toString()));
        QTest::qWait(1000);
        qsizetype after = 0;
        for (const auto &request : std::as_const(mServer.requests)) {
            after += request.value("path") == "/full/page" ? 1 : 0;
        }
        QCOMPARE(after, pageRequests);
        QVERIFY(!fullText().isEmpty());
    }

private:
    Akonadi::CollectionCreateJob *subscribe(const Akonadi::Collection &parent, const QString &name, const QUrl &address)
    {
        Akonadi::Collection feed;
        feed.setParentCollection(parent);
        feed.setName(name);
        feed.addAttribute(new FeedAttribute(address));
        return new Akonadi::CollectionCreateJob(feed, this);
    }

    Akonadi::Collection collection(const QString &remoteId)
    {
        auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
        job->fetchScope().setResource(mInstance.identifier());
        if (!job->exec()) {
            return {};
        }
        const auto collections = job->collections();
        for (const Akonadi::Collection &candidate : collections) {
            if (candidate.remoteId() == remoteId) {
                return candidate;
            }
        }
        return {};
    }

    /** Runs @p job and returns the new collection's id, or -1 when it failed. */
    Akonadi::Collection::Id createdId(Akonadi::CollectionCreateJob *job)
    {
        // exec() deletes the job, so read its result before it returns.
        Akonadi::Collection::Id id = -1;
        connect(job, &KJob::result, this, [&id, job]() {
            if (!job->error()) {
                id = job->collection().id();
            }
        });
        job->exec();
        return id;
    }

    bool exists(Akonadi::Collection::Id id)
    {
        auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection(id), Akonadi::CollectionFetchJob::Base, this);
        return job->exec() && !job->collections().isEmpty();
    }

    FeedStatus status(const QUrl &address)
    {
        const Akonadi::Collection feed = collection(address.toString());
        const auto *attribute = feed.attribute<FeedAttribute>();
        return attribute ? attribute->status() : FeedStatus{};
    }

    Akonadi::Item::List articles(const QUrl &address)
    {
        const Akonadi::Collection feed = collection(address.toString());
        if (!feed.isValid()) {
            return {};
        }
        auto job = new Akonadi::ItemFetchJob(feed, this);
        job->fetchScope().fetchFullPayload(true);
        return job->exec() ? job->items() : Akonadi::Item::List{};
    }

    Akonadi::Item article(const QUrl &address, const QString &remoteId)
    {
        const auto items = articles(address);
        for (const Akonadi::Item &item : items) {
            if (item.remoteId() == remoteId) {
                return item;
            }
        }
        return {};
    }

    TestFeedServer mServer;
    Akonadi::AgentInstance mInstance;
    Akonadi::Collection mRoot;
};

QTEST_AKONADIMAIN(FeedResourceTest)
#include "feedresourcetest.moc"
