/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../nextcloudnewsclient.h"
#include "../../feedresource/autotests/testfeedserver.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudNews;

namespace
{
constexpr int waitMs = 10000;
const QString api = u"/index.php/apps/news/api/v1-3"_s;

const QByteArray foldersJson =
    "{\"folders\":[{\"id\":3,\"name\":\"Tech\",\"opened\":true,\"feeds\":[]},{\"id\":4,\"name\":\"News\",\"opened\":false,\"feeds\":[]}]}";
const QByteArray feedsJson =
    "{\"feeds\":[{\"id\":5,\"url\":\"https://planet.kde.org/atom.xml\",\"title\":\"Planet "
    "KDE\",\"link\":\"https://planet.kde.org/\",\"folderId\":3,\"unreadCount\":2,"
    "\"pinned\":true,\"updateErrorCount\":0,\"lastUpdateError\":null,\"added\":1,\"ordering\":0,\"faviconLink\":null},"
    "{\"id\":6,\"url\":\"https://broken.example/feed\",\"title\":\"Broken\",\"link\":null,\"folderId\":null,\"unreadCount\":0,\"pinned\":false,"
    "\"updateErrorCount\":3,\"lastUpdateError\":\"404\",\"ordering\":1}],\"starredCount\":7,\"newestItemId\":991}";
const QByteArray itemsJson =
    "{\"items\":[{\"id\":990,\"guid\":\"tag:1\",\"guidHash\":\"h1\",\"url\":\"https://planet.kde.org/"
    "1\",\"title\":\"One\",\"author\":\"Ada\",\"pubDate\":1764579600,"
    "\"updatedDate\":null,\"body\":\"<p>Body</p>\",\"enclosureMime\":null,\"enclosureLink\":null,\"mediaThumbnail\":null,\"mediaDescription\":null,"
    "\"feedId\":5,\"unread\":false,\"starred\":true,\"rtl\":false,\"lastModified\":1764579600123456,\"fingerprint\":\"f1\",\"contentHash\":\"c1\"},"
    "{\"id\":991,\"guid\":\"tag:2\",\"guidHash\":\"h2\",\"url\":\"https://planet.kde.org/2\",\"title\":\"Two\",\"author\":\"\",\"pubDate\":1764666000,"
    "\"updatedDate\":1764669600,\"body\":\"\",\"feedId\":5,\"unread\":true,\"starred\":false,\"lastModified\":1764669600000000,\"fingerprint\":\"f2\"}]}";

TestFeedServer::Response json(const QByteArray &body, int status = 200)
{
    return {status, body, {{"Content-Type", "application/json"}}};
}

Account accountFor(const TestFeedServer &server)
{
    QUrl address = server.url(QString());
    address.setPath(QString());
    return {address, u"alice"_s, u"app-pass-word"_s};
}

QJsonObject bodyOf(const QHash<QByteArray, QByteArray> &request)
{
    return QJsonDocument::fromJson(request.value("body")).object();
}

/** Runs a call and waits for its callback. */
template<typename Call>
void run(Call call)
{
    bool called = false;
    call([&called]() {
        called = true;
    });
    QTRY_VERIFY_WITH_TIMEOUT(called, waitMs);
}
} // namespace

class NextcloudNewsClientTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void onlySecureAddressesAreUsed()
    {
        QVERIFY(Client::isSecure(QUrl(u"https://cloud.example.org"_s)));
        QVERIFY(Client::isSecure(QUrl(u"http://127.0.0.1:8080"_s)));
        QVERIFY(Client::isSecure(QUrl(u"http://localhost"_s)));
        QVERIFY(Client::isSecure(QUrl(u"http://[::1]:8080"_s)));
        QVERIFY(!Client::isSecure(QUrl(u"http://cloud.example.org"_s)));
        QVERIFY(!Client::isSecure(QUrl(u"ftp://cloud.example.org"_s)));
        QVERIFY(!Client::isSecure(QUrl()));

        Client client({QUrl(u"http://192.0.2.1"_s), u"alice"_s, u"secret"_s});
        Error result;
        bool called = false;
        client.version([&](const Error &error, const QString &) {
            result = error;
            called = true;
        });
        QVERIFY(called);
        QCOMPARE(result.kind, Error::Kind::Insecure);
    }

    void apiBaseKeepsSubdirectories()
    {
        QCOMPARE(Client::apiBase(QUrl(u"https://cloud.example.org"_s)), QUrl(u"https://cloud.example.org/index.php/apps/news/api/v1-3"_s));
        QCOMPARE(Client::apiBase(QUrl(u"https://example.org/nextcloud/"_s)), QUrl(u"https://example.org/nextcloud/index.php/apps/news/api/v1-3"_s));
    }

    void versionSendsCredentialsInTheHeaderOnly()
    {
        TestFeedServer server;
        server.responses.insert(api + u"/version"_s, json("{\"version\":\"30.0.0\"}"));
        Client client(accountFor(server));
        QString version;
        run([&](auto finished) {
            client.version([&, finished](const Error &error, const QString &value) {
                QVERIFY(!error);
                version = value;
                finished();
            });
        });
        QCOMPARE(version, u"30.0.0"_s);
        QCOMPARE(server.requests.size(), 1);
        const auto &request = server.requests.constFirst();
        QCOMPARE(request.value("method"), QByteArray("GET"));
        QCOMPARE(request.value("authorization"), QByteArray("Basic ") + QByteArray("alice:app-pass-word").toBase64());
        QVERIFY(!request.value("path").contains("app-pass-word"));
        QCOMPARE(request.value("ocs-apirequest"), QByteArray("true"));
    }

    void errorsAreClassified_data()
    {
        QTest::addColumn<int>("status");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<int>("kind");
        QTest::newRow("unauthorized") << 401 << QByteArray("{}") << int(Error::Kind::Unauthorized);
        QTest::newRow("no news app") << 404 << QByteArray("not found") << int(Error::Kind::NewsMissing);
        QTest::newRow("server error") << 500 << QByteArray("boom") << int(Error::Kind::Server);
        QTest::newRow("maintenance") << 503 << QByteArray("{}") << int(Error::Kind::Server);
        QTest::newRow("not json") << 200 << QByteArray("<html>") << int(Error::Kind::InvalidResponse);
        QTest::newRow("no version") << 200 << QByteArray("{}") << int(Error::Kind::InvalidResponse);
    }

    void errorsAreClassified()
    {
        QFETCH(int, status);
        QFETCH(QByteArray, body);
        QFETCH(int, kind);
        TestFeedServer server;
        server.responses.insert(api + u"/version"_s, json(body, status));
        Client client(accountFor(server));
        Error result;
        run([&](auto finished) {
            client.version([&, finished](const Error &error, const QString &) {
                result = error;
                finished();
            });
        });
        QCOMPARE(int(result.kind), kind);
        QCOMPARE(result.httpStatus, status == 200 ? 200 : status);
        QVERIFY(!result.message.isEmpty());
    }

    void redirectsAreNotFollowed()
    {
        TestFeedServer server;
        server.responses.insert(api + u"/version"_s, {302, {}, {{"Location", "https://elsewhere.example/version"}}});
        Client client(accountFor(server));
        Error result;
        run([&](auto finished) {
            client.version([&, finished](const Error &error, const QString &) {
                result = error;
                finished();
            });
        });
        QCOMPARE(result.kind, Error::Kind::Redirected);
        QVERIFY(result.message.contains(u"elsewhere.example"_s));
        QCOMPARE(server.requests.size(), 1);
    }

    void unreachableServers()
    {
        quint16 port = 0;
        {
            TestFeedServer closed;
            port = closed.serverPort();
        }
        Client client({QUrl(u"http://127.0.0.1:%1"_s.arg(port)), u"alice"_s, u"secret"_s});
        Error result;
        run([&](auto finished) {
            client.folders([&, finished](const Error &error, const QList<Folder> &) {
                result = error;
                finished();
            });
        });
        QCOMPARE(result.kind, Error::Kind::Unreachable);
    }

    void parsesFoldersFeedsAndItems()
    {
        const auto folders = parseFolders(foldersJson);
        QVERIFY(folders);
        QCOMPARE(folders->size(), 2);
        QCOMPARE(folders->at(0).id, 3);
        QCOMPARE(folders->at(0).name, u"Tech"_s);

        const auto feeds = parseFeeds(feedsJson);
        QVERIFY(feeds);
        QCOMPARE(feeds->starredCount, 7);
        QCOMPARE(feeds->newestItemId, 991);
        QCOMPARE(feeds->feeds.size(), 2);
        const Feed &kde = feeds->feeds.at(0);
        QCOMPARE(kde.url, QUrl(u"https://planet.kde.org/atom.xml"_s));
        QCOMPARE(kde.link, QUrl(u"https://planet.kde.org/"_s));
        QCOMPARE(kde.folderId, 3);
        QCOMPARE(kde.unreadCount, 2);
        QVERIFY(kde.pinned);
        QCOMPARE(kde.ordering, 0);
        const Feed &broken = feeds->feeds.at(1);
        QCOMPARE(broken.ordering, 1);
        QCOMPARE(broken.folderId, 0);
        QVERIFY(broken.link.isEmpty());
        QCOMPARE(broken.updateErrorCount, 3);
        QCOMPARE(broken.lastUpdateError, u"404"_s);

        const auto items = parseItems(itemsJson);
        QVERIFY(items);
        QCOMPARE(items->size(), 2);
        const Item &one = items->at(0);
        QCOMPARE(one.id, 990);
        QCOMPARE(one.feedId, 5);
        QCOMPARE(one.guid, u"tag:1"_s);
        QCOMPARE(one.published, QDateTime::fromSecsSinceEpoch(1764579600, QTimeZone::UTC));
        QVERIFY(!one.updated.isValid());
        QVERIFY(!one.unread);
        QVERIFY(one.starred);
        QCOMPARE(one.lastModified, 1764579600123456);
        QCOMPARE(items->at(1).updated, QDateTime::fromSecsSinceEpoch(1764669600, QTimeZone::UTC));

        QVERIFY(!parseFolders("[]"));
        QVERIFY(!parseFeeds("{\"feeds\":\"nope\"}"));
        QVERIFY(!parseItems("not json"));
    }

    void itemsBecomeArticles()
    {
        const Item item = parseItems(itemsJson)->at(0);
        const OpusMC::Feeds::Article article = toArticle(item);
        QCOMPARE(article.id, u"tag:1"_s);
        QCOMPARE(article.title, u"One"_s);
        QCOMPARE(article.link, QUrl(u"https://planet.kde.org/1"_s));
        QCOMPARE(article.author, u"Ada"_s);
        QCOMPARE(article.published, item.published);
        QCOMPARE(article.content, u"<p>Body</p>"_s);
    }

    void folderRequests()
    {
        TestFeedServer server;
        server.responses.insert(api + u"/folders"_s, json(foldersJson));
        server.responses.insert(u"POST "_s + api + u"/folders"_s, json("{\"folders\":[{\"id\":9,\"name\":\"Science\"}]}"));
        server.responses.insert(api + u"/folders/9"_s, json({}));
        server.responses.insert(api + u"/folders/9/read"_s, json({}));
        Client client(accountFor(server));

        QList<Folder> listed;
        run([&](auto finished) {
            client.folders([&, finished](const Error &error, const QList<Folder> &folders) {
                QVERIFY(!error);
                listed = folders;
                finished();
            });
        });
        QCOMPARE(listed.size(), 2);

        Folder created;
        run([&](auto finished) {
            client.createFolder(u"Science"_s, [&, finished](const Error &error, const Folder &folder) {
                QVERIFY(!error);
                created = folder;
                finished();
            });
        });
        QCOMPARE(created.id, 9);
        QCOMPARE(server.requests.last().value("method"), QByteArray("POST"));
        QCOMPARE(bodyOf(server.requests.last()).value(u"name"_s).toString(), u"Science"_s);
        QCOMPARE(server.requests.last().value("content-type"), QByteArray("application/json"));

        run([&](auto finished) {
            client.renameFolder(9, u"Sciences"_s, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(server.requests.last().value("method"), QByteArray("PUT"));
        QCOMPARE(bodyOf(server.requests.last()).value(u"name"_s).toString(), u"Sciences"_s);

        run([&](auto finished) {
            client.markFolderRead(9, 991, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(server.requests.last().value("path"), (api + u"/folders/9/read"_s).toLatin1());
        QCOMPARE(bodyOf(server.requests.last()).value(u"newestItemId"_s).toInteger(), 991);

        run([&](auto finished) {
            client.deleteFolder(9, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(server.requests.last().value("method"), QByteArray("DELETE"));
    }

    void rejectedChangesCarryTheServerMessage()
    {
        TestFeedServer server;
        server.responses.insert(u"POST "_s + api + u"/folders"_s, json("{\"message\":\"folder name already exists\"}", 409));
        Client client(accountFor(server));
        Error result;
        run([&](auto finished) {
            client.createFolder(u"Tech"_s, [&, finished](const Error &error, const Folder &) {
                result = error;
                finished();
            });
        });
        QCOMPARE(result.kind, Error::Kind::Rejected);
        QCOMPARE(result.httpStatus, 409);
        QVERIFY(result.message.contains(u"already exists"_s));
    }

    void feedRequests()
    {
        TestFeedServer server;
        server.responses.insert(api + u"/feeds"_s, json(feedsJson));
        server.responses.insert(
            u"POST "_s + api + u"/feeds"_s,
            json("{\"feeds\":[{\"id\":7,\"url\":\"https://new.example/feed\",\"title\":\"New\",\"folderId\":null,\"unreadCount\":1}],\"newestItemId\":992}"));
        server.responses.insert(api + u"/feeds/7/rename"_s, json({}));
        server.responses.insert(api + u"/feeds/7/move"_s, json({}));
        server.responses.insert(api + u"/feeds/7/read"_s, json({}));
        server.responses.insert(api + u"/feeds/7"_s, json({}));
        Client client(accountFor(server));

        FeedList list;
        run([&](auto finished) {
            client.feeds([&, finished](const Error &error, const FeedList &feeds) {
                QVERIFY(!error);
                list = feeds;
                finished();
            });
        });
        QCOMPARE(list.feeds.size(), 2);

        Feed added;
        run([&](auto finished) {
            client.addFeed(QUrl(u"https://new.example/feed"_s), 0, [&, finished](const Error &error, const Feed &feed) {
                QVERIFY(!error);
                added = feed;
                finished();
            });
        });
        QCOMPARE(added.id, 7);
        QJsonObject body = bodyOf(server.requests.last());
        QCOMPARE(body.value(u"url"_s).toString(), u"https://new.example/feed"_s);
        QVERIFY(body.value(u"folderId"_s).isNull());

        run([&](auto finished) {
            client.renameFeed(7, u"Renamed"_s, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(bodyOf(server.requests.last()).value(u"feedTitle"_s).toString(), u"Renamed"_s);

        run([&](auto finished) {
            client.moveFeed(7, 3, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(bodyOf(server.requests.last()).value(u"folderId"_s).toInteger(), 3);
        run([&](auto finished) {
            client.moveFeed(7, 0, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QVERIFY(bodyOf(server.requests.last()).value(u"folderId"_s).isNull());

        run([&](auto finished) {
            client.markFeedRead(7, 992, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(bodyOf(server.requests.last()).value(u"newestItemId"_s).toInteger(), 992);

        run([&](auto finished) {
            client.deleteFeed(7, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(server.requests.last().value("method"), QByteArray("DELETE"));
        QCOMPARE(server.requests.last().value("path"), (api + u"/feeds/7"_s).toLatin1());
    }

    void itemRequests()
    {
        TestFeedServer server;
        server.responses.insert(api + u"/items?batchSize=50&offset=990&type=0&id=5&getRead=false&oldestFirst=true"_s, json(itemsJson));
        server.responses.insert(api + u"/items/updated?lastModified=1764579600123456&type=3&id=0"_s, json(itemsJson));
        for (const auto &path : {u"/items/read/multiple"_s, u"/items/unread/multiple"_s, u"/items/star/multiple"_s, u"/items/unstar/multiple"_s}) {
            server.responses.insert(api + path, json({}));
        }
        Client client(accountFor(server));

        ItemQuery query;
        query.type = ItemQuery::Type::Feed;
        query.id = 5;
        query.batchSize = 50;
        query.offset = 990;
        query.includeRead = false;
        query.oldestFirst = true;
        QList<Item> items;
        run([&](auto finished) {
            client.items(query, [&, finished](const Error &error, const QList<Item> &value) {
                QVERIFY2(!error, qPrintable(error.message));
                items = value;
                finished();
            });
        });
        QCOMPARE(items.size(), 2);

        items.clear();
        run([&](auto finished) {
            client.updatedItems(1764579600123456, ItemQuery::Type::All, 0, [&, finished](const Error &error, const QList<Item> &value) {
                QVERIFY2(!error, qPrintable(error.message));
                items = value;
                finished();
            });
        });
        QCOMPARE(items.size(), 2);

        const QList<std::pair<ItemChange, QString>> changes{
            {ItemChange::Read, u"/items/read/multiple"_s},
            {ItemChange::Unread, u"/items/unread/multiple"_s},
            {ItemChange::Star, u"/items/star/multiple"_s},
            {ItemChange::Unstar, u"/items/unstar/multiple"_s},
        };
        for (const auto &[change, path] : changes) {
            run([&](auto finished) {
                client.changeItems(change, {990, 991}, [finished](const Error &error) {
                    QVERIFY(!error);
                    finished();
                });
            });
            QCOMPARE(server.requests.last().value("method"), QByteArray("POST"));
            QCOMPARE(server.requests.last().value("path"), (api + path).toLatin1());
            const QJsonArray ids = bodyOf(server.requests.last()).value(u"itemIds"_s).toArray();
            QCOMPARE(ids.size(), 2);
            QCOMPARE(ids.at(1).toInteger(), 991);
        }

        // Nothing to change sends nothing.
        const qsizetype before = server.requests.size();
        bool called = false;
        client.changeItems(ItemChange::Read, {}, [&called](const Error &error) {
            QVERIFY(!error);
            called = true;
        });
        QVERIFY(called);
        QCOMPARE(server.requests.size(), before);
    }
};

QTEST_GUILESS_MAIN(NextcloudNewsClientTest)
#include "nextcloudnewsclienttest.moc"
