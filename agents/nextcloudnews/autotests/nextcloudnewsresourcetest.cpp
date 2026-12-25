/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../../feedresource/autotests/testfeedserver.h"
#include "articlesync.h"
#include "feedattribute.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/AttributeFactory>
#include <Akonadi/CollectionCreateJob>
#include <Akonadi/CollectionDeleteJob>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/CollectionModifyJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <Akonadi/ServerManager>
#include <akonadi/qtest_akonadi.h>

#include <QDBusInterface>
#include <QDBusReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::Feeds;

namespace
{
constexpr int timeoutMs = 30000;
const QByteArray readFlag("\\SEEN");
const QByteArray starredFlag("\\FLAGGED");
const QString api = u"/index.php/apps/news/api/v1-3"_s;

TestFeedServer::Response json(const QByteArray &body)
{
    return {200, body, {{"Content-Type", "application/json"}}};
}

QByteArray item(int id, int feedId, const QByteArray &title, bool unread, bool starred, qint64 lastModified)
{
    return "{\"id\":" + QByteArray::number(id) + ",\"guid\":\"guid-" + QByteArray::number(id) + "\",\"guidHash\":\"h" + QByteArray::number(id)
        + "\",\"url\":\"https://kde.example/" + QByteArray::number(id) + "\",\"title\":\"" + title + "\",\"author\":\"Ada\",\"pubDate\":1764579600,"
        + "\"updatedDate\":null,\"body\":\"<p>" + title + "</p>\",\"feedId\":" + QByteArray::number(feedId) + ",\"unread\":" + (unread ? "true" : "false")
        + ",\"starred\":" + (starred ? "true" : "false") + ",\"lastModified\":" + QByteArray::number(lastModified) + "}";
}
} // namespace

class NextcloudNewsResourceTest : public QObject
{
    Q_OBJECT

private:
    TestFeedServer mServer;
    Akonadi::AgentInstance mInstance;

    QString serverAddress() const
    {
        QUrl address = mServer.url(QString());
        address.setPath(QString());
        return address.toString();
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

    Akonadi::Item::List articles(const QString &feedRemoteId)
    {
        const Akonadi::Collection feed = collection(feedRemoteId);
        if (!feed.isValid()) {
            return {};
        }
        auto job = new Akonadi::ItemFetchJob(feed, this);
        job->fetchScope().fetchFullPayload(true);
        return job->exec() ? job->items() : Akonadi::Item::List{};
    }

    Akonadi::Item article(const QString &feedRemoteId, const QString &remoteId)
    {
        const auto items = articles(feedRemoteId);
        for (const Akonadi::Item &candidate : items) {
            if (candidate.remoteId() == remoteId) {
                return candidate;
            }
        }
        return {};
    }

    /** Returns the requests received for @p method and @p path since @p from. */
    QList<QHash<QByteArray, QByteArray>> requestsTo(const QByteArray &method, const QString &path, qsizetype from = 0) const
    {
        QList<QHash<QByteArray, QByteArray>> result;
        for (qsizetype i = from; i < mServer.requests.size(); ++i) {
            const auto &request = mServer.requests.at(i);
            if (request.value("method") == method && request.value("path") == (api + path).toLatin1()) {
                result.append(request);
            }
        }
        return result;
    }

    static QList<qint64> itemIds(const QHash<QByteArray, QByteArray> &request)
    {
        QList<qint64> ids;
        const QJsonArray array = QJsonDocument::fromJson(request.value("body")).object().value(u"itemIds"_s).toArray();
        for (const QJsonValue &value : array) {
            ids.append(value.toInteger());
        }
        return ids;
    }

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
        Akonadi::AttributeFactory::registerAttribute<FeedAttribute>();

        mServer.responses.insert(api + u"/folders"_s, json("{\"folders\":[{\"id\":3,\"name\":\"Tech\"}]}"));
        mServer.responses.insert(
            api + u"/feeds"_s,
            json("{\"feeds\":[{\"id\":5,\"url\":\"https://kde.example/feed\",\"link\":\"https://kde.example/"
                 "\",\"title\":\"KDE\",\"folderId\":3,\"unreadCount\":1},"
                 "{\"id\":6,\"url\":\"https://top.example/feed\",\"title\":\"Top\",\"folderId\":null,\"updateErrorCount\":2,\"lastUpdateError\":\"timeout\"}],"
                 "\"starredCount\":1,\"newestItemId\":2}"));
        mServer.responses.insert(api + u"/items?batchSize=-1&offset=0&type=0&id=5&getRead=true&oldestFirst=false"_s,
                                 json("{\"items\":[" + item(1, 5, "First", true, false, 100) + "," + item(2, 5, "Second", false, true, 200) + "]}"));
        mServer.responses.insert(api + u"/items?batchSize=-1&offset=0&type=0&id=6&getRead=true&oldestFirst=false"_s, json("{\"items\":[]}"));
        for (const auto &path : {u"/items/read/multiple"_s, u"/items/unread/multiple"_s, u"/items/star/multiple"_s, u"/items/unstar/multiple"_s}) {
            mServer.responses.insert(api + path, json("{}"));
        }

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_opusmc_nextcloud_news_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();

        // Until the Accounts window exists, the account is set over D-Bus.
        QDBusInterface account(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, mInstance.identifier()),
                               u"/NextcloudNews"_s,
                               u"org.kde.opusmc.NextcloudNews"_s);
        QTRY_VERIFY_WITH_TIMEOUT(account.isValid(), timeoutMs);
        const QDBusReply<void> reply = account.call(u"configureAccount"_s, serverAddress(), u"alice"_s, u"app-password"_s);
        QVERIFY2(reply.isValid(), qPrintable(reply.error().message()));
    }

    void downloadsTheWholeAccount()
    {
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"feed:5"_s).isValid(), timeoutMs);
        const Akonadi::Collection root = collection(u"nextcloud-news"_s);
        QVERIFY(root.isValid());
        QVERIFY(root.contentMimeTypes().contains(articleMimeType));
        const Akonadi::Collection tech = collection(u"folder:3"_s);
        QCOMPARE(tech.name(), u"Tech"_s);
        QCOMPARE(tech.parentCollection().id(), root.id());
        const Akonadi::Collection kde = collection(u"feed:5"_s);
        QCOMPARE(kde.parentCollection().id(), tech.id());
        QCOMPARE(kde.attribute<FeedAttribute>()->address(), QUrl(u"https://kde.example/feed"_s));
        QCOMPARE(kde.attribute<FeedAttribute>()->status().site, QUrl(u"https://kde.example/"_s));
        const Akonadi::Collection top = collection(u"feed:6"_s);
        QCOMPARE(top.parentCollection().id(), root.id());
        QCOMPARE(top.attribute<FeedAttribute>()->status().errorCount, 2);
        QCOMPARE(top.attribute<FeedAttribute>()->status().lastError, u"timeout"_s);

        mInstance.synchronize();
        QTRY_COMPARE_WITH_TIMEOUT(articles(u"feed:5"_s).size(), 2, timeoutMs);
        const Akonadi::Item first = article(u"feed:5"_s, u"1"_s);
        QCOMPARE(decodeArticle(first.payload<QByteArray>())->title, u"First"_s);
        QVERIFY(!first.hasFlag(readFlag));
        const Akonadi::Item second = article(u"feed:5"_s, u"2"_s);
        QVERIFY(second.hasFlag(readFlag));
        QVERIFY(second.hasFlag(starredFlag));
        // The password travels only in the Authorization header.
        QCOMPARE(mServer.requests.constLast().value("authorization"), QByteArray("Basic ") + QByteArray("alice:app-password").toBase64());
    }

    void changesMadeOfflineAreSentWhenBackOnline()
    {
        mInstance.setIsOnline(false);
        QTRY_VERIFY_WITH_TIMEOUT(!Akonadi::AgentManager::self()->instance(mInstance.identifier()).isOnline(), timeoutMs);
        const qsizetype before = mServer.requests.size();

        Akonadi::Item first = article(u"feed:5"_s, u"1"_s);
        first.setFlag(readFlag);
        first.setFlag(starredFlag);
        auto modify = new Akonadi::ItemModifyJob(first, this);
        modify->setIgnorePayload(true);
        AKVERIFYEXEC(modify);

        // Offline: the change is local at once, and nothing reaches the server.
        QVERIFY(article(u"feed:5"_s, u"1"_s).hasFlag(readFlag));
        QTest::qWait(1500);
        QCOMPARE(mServer.requests.size(), before);

        mInstance.setIsOnline(true);
        QTRY_VERIFY_WITH_TIMEOUT(!requestsTo("POST", u"/items/star/multiple"_s, before).isEmpty(), timeoutMs);
        const auto read = requestsTo("POST", u"/items/read/multiple"_s, before);
        QVERIFY(!read.isEmpty());
        QCOMPARE(itemIds(read.constFirst()), (QList<qint64>{1}));
        QCOMPARE(itemIds(requestsTo("POST", u"/items/star/multiple"_s, before).constFirst()), (QList<qint64>{1}));
    }

    void laterUpdatesFetchOnlyChanges()
    {
        mServer.responses.insert(api + u"/items/updated?lastModified=200&type=0&id=5"_s,
                                 json("{\"items\":[" + item(3, 5, "Third", true, false, 300) + "," + item(2, 5, "Second", true, false, 250) + "]}"));
        const qsizetype before = mServer.requests.size();
        Akonadi::AgentManager::self()->synchronizeCollection(collection(u"feed:5"_s));
        QTRY_COMPARE_WITH_TIMEOUT(articles(u"feed:5"_s).size(), 3, timeoutMs);
        // Another client marked the second article unread and unstarred.
        QTRY_VERIFY_WITH_TIMEOUT(!article(u"feed:5"_s, u"2"_s).hasFlag(readFlag), timeoutMs);
        QVERIFY(!article(u"feed:5"_s, u"2"_s).hasFlag(starredFlag));
        QVERIFY(requestsTo("GET", u"/items?batchSize=-1&offset=0&type=0&id=5&getRead=true&oldestFirst=false"_s, before).isEmpty());
    }

    void foldersAndFeedsAreChangedOnTheServer()
    {
        mServer.responses.insert(u"POST "_s + api + u"/folders"_s, json("{\"folders\":[{\"id\":9,\"name\":\"Science\"}]}"));
        mServer.responses.insert(u"POST "_s + api + u"/feeds"_s,
                                 json("{\"feeds\":[{\"id\":7,\"url\":\"https://new.example/feed\",\"title\":\"New\",\"folderId\":9}],\"newestItemId\":3}"));
        mServer.responses.insert(api + u"/items?batchSize=-1&offset=0&type=0&id=7&getRead=true&oldestFirst=false"_s, json("{\"items\":[]}"));
        mServer.responses.insert(api + u"/feeds/7/rename"_s, json("{}"));
        mServer.responses.insert(u"DELETE "_s + api + u"/feeds/7"_s, json("{}"));

        Akonadi::Collection folder;
        folder.setParentCollection(collection(u"nextcloud-news"_s));
        folder.setName(u"Science"_s);
        auto createFolder = new Akonadi::CollectionCreateJob(folder, this);
        AKVERIFYEXEC(createFolder);
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"folder:9"_s).isValid(), timeoutMs);
        QCOMPARE(QJsonDocument::fromJson(requestsTo("POST", u"/folders"_s).constLast().value("body")).object().value(u"name"_s).toString(), u"Science"_s);

        Akonadi::Collection feed;
        feed.setParentCollection(collection(u"folder:9"_s));
        feed.setName(u"New"_s);
        feed.addAttribute(new FeedAttribute(QUrl(u"https://new.example/feed"_s)));
        auto subscribe = new Akonadi::CollectionCreateJob(feed, this);
        AKVERIFYEXEC(subscribe);
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"feed:7"_s).isValid(), timeoutMs);
        const QJsonObject body = QJsonDocument::fromJson(requestsTo("POST", u"/feeds"_s).constLast().value("body")).object();
        QCOMPARE(body.value(u"url"_s).toString(), u"https://new.example/feed"_s);
        QCOMPARE(body.value(u"folderId"_s).toInteger(), 9);
        // The new feed's first download starts once Akonadi has finished the
        // subscription; a change made before then is folded into it.
        QTRY_VERIFY_WITH_TIMEOUT(!requestsTo("GET", u"/items?batchSize=-1&offset=0&type=0&id=7&getRead=true&oldestFirst=false"_s).isEmpty(), timeoutMs);

        Akonadi::Collection renamed = collection(u"feed:7"_s);
        renamed.setName(u"Renamed"_s);
        auto rename = new Akonadi::CollectionModifyJob(renamed, this);
        AKVERIFYEXEC(rename);
        QTRY_VERIFY_WITH_TIMEOUT(!requestsTo("POST", u"/feeds/7/rename"_s).isEmpty(), timeoutMs);

        auto remove = new Akonadi::CollectionDeleteJob(collection(u"feed:7"_s), this);
        AKVERIFYEXEC(remove);
        QTRY_VERIFY_WITH_TIMEOUT(!requestsTo("DELETE", u"/feeds/7"_s).isEmpty(), timeoutMs);
    }
};

QTEST_AKONADIMAIN(NextcloudNewsResourceTest)

#include "nextcloudnewsresourcetest.moc"
