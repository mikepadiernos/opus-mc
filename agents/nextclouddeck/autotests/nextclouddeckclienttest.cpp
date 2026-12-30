/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../nextclouddeckclient.h"
#include "../../feedresource/autotests/testfeedserver.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudDeck;

namespace
{
constexpr int waitMs = 10000;
const QString api = u"/index.php/apps/deck/api/v1.0"_s;

const QByteArray labelJson = "{\"title\":\"Errand\",\"color\":\"31CC7C\",\"boardId\":3,\"cardId\":null,\"id\":5,\"ETag\":\"l5\"}";
const QByteArray boardJson = "{\"title\":\"Home\",\"owner\":{\"primaryKey\":\"alice\",\"uid\":\"alice\",\"displayname\":\"Alice\"},\"color\":\"0082c9\","
                             "\"archived\":false,\"labels\":["
    + labelJson
    + "],\"acl\":[],\"permissions\":{\"PERMISSION_READ\":true,\"PERMISSION_EDIT\":true,\"PERMISSION_MANAGE\":false,\"PERMISSION_SHARE\":false},"
      "\"users\":[],\"deletedAt\":0,\"lastModified\":1766400000,\"id\":3,\"ETag\":\"b3\"}";
const QByteArray cardJson = "{\"title\":\"Buy milk\",\"description\":\"From the **market**\",\"stackId\":8,\"type\":\"plain\",\"lastModified\":1766400100,"
                            "\"createdAt\":1766300000,\"labels\":["
    + labelJson
    + "],\"assignedUsers\":[],\"owner\":{\"primaryKey\":\"alice\",\"uid\":\"alice\",\"displayname\":\"Alice\"},\"order\":1,\"archived\":false,"
      "\"done\":null,\"duedate\":\"2026-12-24T18:00:00+00:00\",\"deletedAt\":0,\"id\":11,\"ETag\":\"c11\"}";
// A card from a server before Deck 1.12: no done field, and the owner as a user id.
const QByteArray oldCardJson =
    "{\"title\":\"Paint\",\"description\":\"\",\"stackId\":9,\"type\":\"plain\",\"lastModified\":1766400200,"
    "\"createdAt\":1766300000,\"labels\":[],\"owner\":\"alice\",\"order\":0,\"archived\":false,\"duedate\":null,\"id\":12}";
const QByteArray stacksJson = "[{\"title\":\"Done\",\"boardId\":3,\"deletedAt\":0,\"lastModified\":1766400200,\"cards\":[" + oldCardJson
    + "],\"order\":2,\"id\":9,\"ETag\":\"s9\"},{\"title\":\"To do\",\"boardId\":3,\"deletedAt\":0,\"lastModified\":1766400100,\"cards\":[" + cardJson
    + "],\"order\":0,\"id\":8,\"ETag\":\"s8\"}]";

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

/** Waits for a call that reports only an error, and returns it. */
Error result(const std::function<void(Client::Done)> &call)
{
    Error error{Error::Kind::Unreachable, 0, u"no answer"_s};
    run([&](auto finished) {
        call([&error, finished](const Error &value) {
            error = value;
            finished();
        });
    });
    return error;
}
} // namespace

class NextcloudDeckClientTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void onlySecureAddressesAreUsed()
    {
        QVERIFY(Client::isSecure(QUrl(u"https://cloud.example.org"_s)));
        QVERIFY(Client::isSecure(QUrl(u"http://127.0.0.1:8080"_s)));
        QVERIFY(Client::isSecure(QUrl(u"http://localhost"_s)));
        QVERIFY(!Client::isSecure(QUrl(u"http://cloud.example.org"_s)));
        QVERIFY(!Client::isSecure(QUrl()));

        Client client({QUrl(u"http://192.0.2.1"_s), u"alice"_s, u"secret"_s});
        Error error;
        bool called = false;
        client.boards([&](const Error &value, const QList<Board> &) {
            error = value;
            called = true;
        });
        QVERIFY(called);
        QCOMPARE(error.kind, Error::Kind::Insecure);
    }

    void apiBaseKeepsSubdirectories()
    {
        QCOMPARE(Client::apiBase(QUrl(u"https://cloud.example.org"_s)), QUrl(u"https://cloud.example.org/index.php/apps/deck/api/v1.0"_s));
        QCOMPARE(Client::apiBase(QUrl(u"https://example.org/nextcloud/"_s)), QUrl(u"https://example.org/nextcloud/index.php/apps/deck/api/v1.0"_s));
    }

    void parsesBoardsStacksAndCards()
    {
        const auto boards = parseBoards("[" + boardJson + "]");
        QVERIFY(boards);
        QCOMPARE(boards->size(), 1);
        const Board &home = boards->constFirst();
        QCOMPARE(home.id, 3);
        QCOMPARE(home.title, u"Home"_s);
        QCOMPARE(home.color, u"0082c9"_s);
        QCOMPARE(home.etag, u"b3"_s);
        QVERIFY(home.canEdit);
        QVERIFY(!home.canManage);
        QVERIFY(!home.deleted);
        QCOMPARE(home.labels.size(), 1);
        QCOMPARE(home.labels.constFirst().title, u"Errand"_s);

        const auto stacks = parseStacks(stacksJson);
        QVERIFY(stacks);
        // In the board's order, not the answer's.
        QCOMPARE(stacks->size(), 2);
        QCOMPARE(stacks->at(0).title, u"To do"_s);
        QCOMPARE(stacks->at(1).title, u"Done"_s);
        const Card &milk = stacks->at(0).cards.constFirst();
        QCOMPARE(milk.id, 11);
        QCOMPARE(milk.stackId, 8);
        QCOMPARE(milk.title, u"Buy milk"_s);
        QCOMPARE(milk.description, u"From the **market**"_s);
        QCOMPARE(milk.owner, u"alice"_s);
        QCOMPARE(milk.order, 1);
        QCOMPARE(milk.due, QDateTime(QDate(2026, 12, 24), QTime(18, 0), QTimeZone::UTC));
        QVERIFY(milk.hasDone);
        QVERIFY(!milk.done.isValid());
        QCOMPARE(milk.labels.constFirst().id, 5);
        QCOMPARE(milk.created, QDateTime::fromSecsSinceEpoch(1766300000, QTimeZone::UTC));
        QCOMPARE(milk.lastModified, 1766400100);
        QCOMPARE(milk.etag, u"c11"_s);
        const Card &paint = stacks->at(1).cards.constFirst();
        QVERIFY(!paint.hasDone);
        QCOMPARE(paint.owner, u"alice"_s);
        QVERIFY(!paint.due.isValid());
        QVERIFY(paint.etag.isEmpty());

        QVERIFY(!parseBoards("{}"));
        QVERIFY(!parseStacks("[{\"title\":\"no id\"}]"));
        QVERIFY(!parseCard("[]"));
        QCOMPARE(parseLabel(labelJson)->color, u"31CC7C"_s);
    }

    void listsBoardsWithCredentialsInTheHeaderOnly()
    {
        TestFeedServer server;
        server.responses.insert(u"GET "_s + api + u"/boards?details=true"_s, json("[" + boardJson + "]"));
        Client client(accountFor(server));
        QList<Board> boards;
        run([&](auto finished) {
            client.boards([&, finished](const Error &error, const QList<Board> &value) {
                QVERIFY(!error);
                boards = value;
                finished();
            });
        });
        QCOMPARE(boards.size(), 1);
        const auto &request = server.requests.constFirst();
        QCOMPARE(request.value("authorization"), QByteArray("Basic ") + QByteArray("alice:app-pass-word").toBase64());
        QVERIFY(!request.value("path").contains("app-pass-word"));
        QCOMPARE(request.value("ocs-apirequest"), QByteArray("true"));
    }

    void sendsCardChanges()
    {
        TestFeedServer server;
        const QString card = api + u"/boards/3/stacks/8/cards/11"_s;
        server.responses.insert(u"POST "_s + api + u"/boards/3/stacks/8/cards"_s, json(cardJson));
        server.responses.insert(u"PUT "_s + card, json(cardJson));
        server.responses.insert(u"PUT "_s + card + u"/reorder"_s, json("[]"));
        server.responses.insert(u"PUT "_s + card + u"/assignLabel"_s, json("{}"));
        server.responses.insert(u"PUT "_s + card + u"/removeLabel"_s, json("{}"));
        server.responses.insert(u"DELETE "_s + card, json(cardJson));
        server.responses.insert(u"POST "_s + api + u"/boards/3/labels"_s, json(labelJson));
        Client client(accountFor(server));

        Card draft;
        draft.title = u"Buy milk"_s;
        draft.description = u"From the **market**"_s;
        draft.due = QDateTime(QDate(2026, 12, 24), QTime(18, 0), QTimeZone::UTC);
        Card created;
        run([&](auto finished) {
            client.createCard(3, 8, draft, [&, finished](const Error &error, const Card &value) {
                QVERIFY(!error);
                created = value;
                finished();
            });
        });
        QCOMPARE(created.id, 11);
        QJsonObject sent = bodyOf(server.requests.at(0));
        QCOMPARE(server.requests.at(0).value("method"), QByteArray("POST"));
        QCOMPARE(sent.value("title"_L1).toString(), u"Buy milk"_s);
        QCOMPARE(sent.value("type"_L1).toString(), u"plain"_s);
        QCOMPARE(sent.value("duedate"_L1).toString(), u"2026-12-24T18:00:00Z"_s);

        // An update sends back the owner, and clears what the card no longer has.
        created.due = {};
        created.done = QDateTime(QDate(2026, 12, 25), QTime(9, 30), QTimeZone::UTC);
        run([&](auto finished) {
            client.updateCard(3, created, [finished](const Error &error, const Card &) {
                QVERIFY(!error);
                finished();
            });
        });
        sent = bodyOf(server.requests.at(1));
        QCOMPARE(server.requests.at(1).value("method"), QByteArray("PUT"));
        QCOMPARE(sent.value("owner"_L1).toString(), u"alice"_s);
        QVERIFY(sent.value("duedate"_L1).isNull());
        QCOMPARE(sent.value("done"_L1).toString(), u"2026-12-25T09:30:00Z"_s);

        QVERIFY(!result([&](Client::Done done) {
            client.moveCard(3, 8, 11, 9, 2, done);
        }));
        QCOMPARE(server.requests.at(2).value("path"), (card + u"/reorder"_s).toLatin1());
        QCOMPARE(bodyOf(server.requests.at(2)).value("stackId"_L1).toInteger(), 9);
        QCOMPARE(bodyOf(server.requests.at(2)).value("order"_L1).toInt(), 2);

        QVERIFY(!result([&](Client::Done done) {
            client.assignLabel(3, 8, 11, 5, done);
        }));
        QCOMPARE(bodyOf(server.requests.at(3)).value("labelId"_L1).toInteger(), 5);
        QVERIFY(!result([&](Client::Done done) {
            client.removeLabel(3, 8, 11, 5, done);
        }));
        QCOMPARE(server.requests.at(4).value("path"), (card + u"/removeLabel"_s).toLatin1());

        Label label;
        run([&](auto finished) {
            client.createLabel(3, u"Errand"_s, u"31CC7C"_s, [&, finished](const Error &error, const Label &value) {
                QVERIFY(!error);
                label = value;
                finished();
            });
        });
        QCOMPARE(label.id, 5);
        QCOMPARE(bodyOf(server.requests.at(5)).value("title"_L1).toString(), u"Errand"_s);

        QVERIFY(!result([&](Client::Done done) {
            client.deleteCard(3, 8, 11, done);
        }));
        QCOMPARE(server.requests.at(6).value("method"), QByteArray("DELETE"));
    }

    void errorsAreClassified_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<int>("status");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<int>("kind");
        const QString boards = u"/boards?details=true"_s;
        const QString card = u"/boards/3/stacks/8/cards/11"_s;
        QTest::newRow("unauthorized") << boards << 401 << QByteArray("{}") << int(Error::Kind::Unauthorized);
        QTest::newRow("no deck app") << boards << 404 << QByteArray("not found") << int(Error::Kind::DeckMissing);
        QTest::newRow("card gone") << card << 404 << QByteArray("{}") << int(Error::Kind::NotFound);
        QTest::newRow("read-only board") << card << 403 << QByteArray("{\"message\":\"Permission denied\"}") << int(Error::Kind::Rejected);
        QTest::newRow("redirect") << boards << 301 << QByteArray() << int(Error::Kind::Redirected);
        QTest::newRow("server error") << boards << 500 << QByteArray("boom") << int(Error::Kind::Server);
        QTest::newRow("not json") << boards << 200 << QByteArray("<html>") << int(Error::Kind::InvalidResponse);
    }

    void errorsAreClassified()
    {
        QFETCH(QString, path);
        QFETCH(int, status);
        QFETCH(QByteArray, body);
        QFETCH(int, kind);
        TestFeedServer server;
        server.responses.insert(api + path, json(body, status));
        Client client(accountFor(server));
        Error error;
        run([&](auto finished) {
            const auto report = [&, finished](const Error &value) {
                error = value;
                finished();
            };
            if (path.startsWith("/boards?"_L1)) {
                client.boards([report](const Error &value, const QList<Board> &) {
                    report(value);
                });
            } else {
                client.card(3, 8, 11, [report](const Error &value, const Card &) {
                    report(value);
                });
            }
        });
        QCOMPARE(int(error.kind), kind);
        QCOMPARE(error.httpStatus, status);
        QVERIFY(!error.message.isEmpty());
    }

    void unreachableServersAreReported()
    {
        quint16 port = 0;
        {
            TestFeedServer closed;
            port = closed.serverPort();
        }
        Client client({QUrl(u"http://127.0.0.1:%1"_s.arg(port)), u"alice"_s, u"secret"_s});
        Error error;
        run([&](auto finished) {
            client.stacks(3, [&, finished](const Error &value, const QList<Stack> &) {
                error = value;
                finished();
            });
        });
        QCOMPARE(error.kind, Error::Kind::Unreachable);
    }
};

QTEST_GUILESS_MAIN(NextcloudDeckClientTest)
#include "nextclouddeckclienttest.moc"
