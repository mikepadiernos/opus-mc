/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../../feedresource/autotests/testfeedserver.h"
#include "../deckmapping.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemCreateJob>
#include <Akonadi/ItemDeleteJob>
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
using namespace OpusMC::NextcloudDeck;

namespace
{
constexpr int timeoutMs = 30000;
const QString api = u"/index.php/apps/deck/api/v1.0"_s;
const QString board = api + u"/boards/3"_s;

TestFeedServer::Response json(const QByteArray &body, int status = 200)
{
    return {status, body, {{"Content-Type", "application/json"}}};
}

QJsonObject label()
{
    return {{u"id"_s, 5}, {u"title"_s, u"Errand"_s}, {u"color"_s, u"31CC7C"_s}, {u"boardId"_s, 3}};
}

QJsonObject card(int id, int stackId, const QString &title, qint64 lastModified, bool withLabel = true)
{
    return {
        {u"id"_s, id},
        {u"stackId"_s, stackId},
        {u"title"_s, title},
        {u"description"_s, u"From the **market**"_s},
        {u"type"_s, u"plain"_s},
        {u"owner"_s, QJsonObject{{u"uid"_s, u"alice"_s}}},
        {u"order"_s, 1},
        {u"archived"_s, false},
        {u"done"_s, QJsonValue::Null},
        {u"duedate"_s, u"2026-12-24T18:00:00+00:00"_s},
        {u"labels"_s, withLabel ? QJsonArray{label()} : QJsonArray{}},
        {u"createdAt"_s, 1766300000},
        {u"lastModified"_s, lastModified},
        {u"ETag"_s, u"c%1-%2"_s.arg(id).arg(lastModified)},
    };
}

QByteArray toJson(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

QByteArray stacks(const QJsonArray &todo, const QJsonArray &done = {})
{
    const QJsonArray array{
        QJsonObject{{u"id"_s, 9}, {u"boardId"_s, 3}, {u"title"_s, u"Done"_s}, {u"order"_s, 2}, {u"cards"_s, done}},
        QJsonObject{{u"id"_s, 8}, {u"boardId"_s, 3}, {u"title"_s, u"To do"_s}, {u"order"_s, 0}, {u"cards"_s, todo}},
    };
    return QJsonDocument(array).toJson(QJsonDocument::Compact);
}
} // namespace

class NextcloudDeckResourceTest : public QObject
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

    Akonadi::Item cardItem(const QString &remoteId)
    {
        const Akonadi::Collection home = collection(u"3"_s);
        if (!home.isValid()) {
            return {};
        }
        auto job = new Akonadi::ItemFetchJob(home, this);
        job->fetchScope().fetchFullPayload(true);
        if (!job->exec()) {
            return {};
        }
        const auto items = job->items();
        for (const Akonadi::Item &candidate : items) {
            if (candidate.remoteId() == remoteId) {
                return candidate;
            }
        }
        return {};
    }

    QString summaryOf(const QString &remoteId)
    {
        const Akonadi::Item item = cardItem(remoteId);
        const auto todo = item.isValid() ? todoFromICal(item.payloadData()) : KCalendarCore::Todo::Ptr();
        return todo ? todo->summary() : QString();
    }

    /** The requests received for @p method and @p path since @p from. */
    QList<QHash<QByteArray, QByteArray>> requestsTo(const QByteArray &method, const QString &path, qsizetype from = 0) const
    {
        QList<QHash<QByteArray, QByteArray>> result;
        for (qsizetype i = from; i < mServer.requests.size(); ++i) {
            const auto &request = mServer.requests.at(i);
            if (request.value("method") == method && request.value("path") == path.toLatin1()) {
                result.append(request);
            }
        }
        return result;
    }

    static QJsonObject bodyOf(const QHash<QByteArray, QByteArray> &request)
    {
        return QJsonDocument::fromJson(request.value("body")).object();
    }

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
        const QJsonObject home{
            {u"id"_s, 3},
            {u"title"_s, u"Home"_s},
            {u"color"_s, u"0082c9"_s},
            {u"archived"_s, false},
            {u"deletedAt"_s, 0},
            {u"labels"_s, QJsonArray{label()}},
            {u"permissions"_s, QJsonObject{{u"PERMISSION_READ"_s, true}, {u"PERMISSION_EDIT"_s, true}, {u"PERMISSION_MANAGE"_s, true}}},
            {u"ETag"_s, u"b3"_s},
        };
        QJsonObject archived = home;
        archived.insert(u"id"_s, 4);
        archived.insert(u"title"_s, u"Old"_s);
        archived.insert(u"archived"_s, true);
        mServer.responses.insert(u"GET "_s + api + u"/boards?details=true"_s, json(QJsonDocument(QJsonArray{home, archived}).toJson()));
        mServer.responses.insert(u"GET "_s + board, json(toJson(home)));
        mServer.responses.insert(u"GET "_s + board + u"/stacks"_s, json(stacks({card(11, 8, u"Buy milk"_s, 1766400100)})));
        mServer.responses.insert(u"GET "_s + board + u"/stacks/8/cards/11"_s, json(toJson(card(11, 8, u"Buy milk"_s, 1766400100))));

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_opusmc_nextcloud_deck_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();

        QDBusInterface account(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, mInstance.identifier()),
                               u"/NextcloudDeck"_s,
                               u"org.kde.opusmc.NextcloudDeck"_s);
        QTRY_VERIFY_WITH_TIMEOUT(account.isValid(), timeoutMs);
        const QDBusReply<void> reply = account.call(u"configureAccount"_s, serverAddress(), u"alice"_s, u"app-password"_s);
        QVERIFY2(reply.isValid(), qPrintable(reply.error().message()));
    }

    void downloadsBoardsAndCards()
    {
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"3"_s).isValid(), timeoutMs);
        const Akonadi::Collection root = collection(u"/"_s);
        const Akonadi::Collection home = collection(u"3"_s);
        QCOMPARE(home.parentCollection().id(), root.id());
        QCOMPARE(home.name(), u"Home"_s);
        QVERIFY(home.contentMimeTypes().contains(KCalendarCore::Todo::todoMimeType()));
        // Archived boards are put away.
        QVERIFY(!collection(u"4"_s).isValid());

        mInstance.synchronize();
        QTRY_VERIFY_WITH_TIMEOUT(cardItem(u"11"_s).isValid(), timeoutMs);
        const Akonadi::Item milk = cardItem(u"11"_s);
        QCOMPARE(milk.remoteRevision(), u"3:8:1766400100:c11-1766400100"_s);
        const auto todo = todoFromICal(milk.payloadData());
        QVERIFY(todo);
        QCOMPARE(todo->summary(), u"Buy milk"_s);
        QCOMPARE(todo->categories(), QStringList{u"Errand"_s});
        QCOMPARE(stackIdOf(todo), 8);
    }

    void sendsChangesAfterCheckingTheCard()
    {
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/8/cards/11"_s, json(toJson(card(11, 8, u"Buy oat milk"_s, 1766400100))));
        Akonadi::Item milk = cardItem(u"11"_s);
        auto todo = todoFromICal(milk.payloadData());
        todo->setSummary(u"Buy oat milk"_s);
        milk.setPayloadFromData(toICal(todo));
        const qsizetype before = mServer.requests.size();
        auto modify = new Akonadi::ItemModifyJob(milk, this);
        AKVERIFYEXEC(modify);

        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("PUT", board + u"/stacks/8/cards/11"_s, before).size(), 1, timeoutMs);
        // The card was read first, to find changes made on the server.
        QVERIFY(!requestsTo("GET", board + u"/stacks/8/cards/11"_s, before).isEmpty());
        const QJsonObject sent = bodyOf(requestsTo("PUT", board + u"/stacks/8/cards/11"_s, before).constFirst());
        QCOMPARE(sent.value("title"_L1).toString(), u"Buy oat milk"_s);
        QCOMPARE(sent.value("owner"_L1).toString(), u"alice"_s);
        QCOMPARE(sent.value("duedate"_L1).toString(), u"2026-12-24T18:00:00Z"_s);
        QVERIFY(sent.value("done"_L1).isNull());
        QTRY_COMPARE_WITH_TIMEOUT(cardItem(u"11"_s).remoteRevision(), u"3:8:1766400100:sent"_s, timeoutMs);
        // The labels did not change, so none were sent.
        QVERIFY(requestsTo("PUT", board + u"/stacks/8/cards/11/assignLabel"_s, before).isEmpty());
    }

    void conflictsKeepBothVersions()
    {
        // Someone else changed the card on the server since it was synced here.
        const QJsonObject changed = card(11, 8, u"Buy milk and bread"_s, 1766400500);
        const QJsonObject copy = card(12, 8, u"Buy soy milk"_s, 1766400600, false);
        mServer.responses.insert(u"GET "_s + board + u"/stacks/8/cards/11"_s, json(toJson(changed)));
        mServer.responses.insert(u"POST "_s + board + u"/stacks/8/cards"_s, json(toJson(copy)));
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/8/cards/12"_s, json(toJson(copy)));
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/8/cards/12/assignLabel"_s, json("{}"));
        mServer.responses.insert(u"GET "_s + board + u"/stacks/8/cards/12"_s, json(toJson(card(12, 8, u"Buy soy milk"_s, 1766400600))));
        mServer.responses.insert(u"GET "_s + board + u"/stacks"_s, json(stacks({changed, card(12, 8, u"Buy soy milk"_s, 1766400600)})));

        Akonadi::Item milk = cardItem(u"11"_s);
        auto todo = todoFromICal(milk.payloadData());
        todo->setSummary(u"Buy soy milk"_s);
        milk.setPayloadFromData(toICal(todo));
        const qsizetype before = mServer.requests.size();
        auto modify = new Akonadi::ItemModifyJob(milk, this);
        AKVERIFYEXEC(modify);

        // This version is saved as a new card, with its label, and the server's comes back.
        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("POST", board + u"/stacks/8/cards"_s, before).size(), 1, timeoutMs);
        QCOMPARE(bodyOf(requestsTo("POST", board + u"/stacks/8/cards"_s, before).constFirst()).value("title"_L1).toString(), u"Buy soy milk"_s);
        QVERIFY(requestsTo("PUT", board + u"/stacks/8/cards/11"_s, before).isEmpty());
        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("PUT", board + u"/stacks/8/cards/12/assignLabel"_s, before).size(), 1, timeoutMs);
        QCOMPARE(bodyOf(requestsTo("PUT", board + u"/stacks/8/cards/12/assignLabel"_s, before).constFirst()).value("labelId"_L1).toInt(), 5);
        QTRY_COMPARE_WITH_TIMEOUT(summaryOf(u"11"_s), u"Buy milk and bread"_s, timeoutMs);
        QTRY_COMPARE_WITH_TIMEOUT(summaryOf(u"12"_s), u"Buy soy milk"_s, timeoutMs);
    }

    void movesCardsBetweenStacks()
    {
        const QJsonObject changed = card(11, 8, u"Buy milk and bread"_s, 1766400500);
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/8/cards/11"_s, json(toJson(changed)));
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/8/cards/11/reorder"_s, json("[]"));
        mServer.responses.insert(u"GET "_s + board + u"/stacks/9/cards/11"_s, json(toJson(card(11, 9, u"Buy milk and bread"_s, 1766400700))));

        Akonadi::Item milk = cardItem(u"11"_s);
        auto todo = todoFromICal(milk.payloadData());
        todo->setCustomProperty(propertyApp, stackIdKey, u"9"_s);
        milk.setPayloadFromData(toICal(todo));
        const qsizetype before = mServer.requests.size();
        auto modify = new Akonadi::ItemModifyJob(milk, this);
        AKVERIFYEXEC(modify);

        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("PUT", board + u"/stacks/8/cards/11/reorder"_s, before).size(), 1, timeoutMs);
        QCOMPARE(bodyOf(requestsTo("PUT", board + u"/stacks/8/cards/11/reorder"_s, before).constFirst()).value("stackId"_L1).toInt(), 9);
        QTRY_COMPARE_WITH_TIMEOUT(cardItem(u"11"_s).remoteRevision(), u"3:9:1766400700:sent"_s, timeoutMs);
    }

    void createsCardsOnTheBoard()
    {
        const QJsonObject paint = card(13, 8, u"Paint the fence"_s, 1766400800, false);
        mServer.responses.insert(u"POST "_s + board + u"/stacks/8/cards"_s, json(toJson(paint)));
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/8/cards/13"_s, json(toJson(paint)));
        mServer.responses.insert(u"GET "_s + board + u"/stacks/8/cards/13"_s, json(toJson(paint)));

        KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
        todo->setSummary(u"Paint the fence"_s);
        Akonadi::Item fresh(KCalendarCore::Todo::todoMimeType());
        fresh.setPayloadFromData(toICal(todo));
        const qsizetype before = mServer.requests.size();
        auto create = new Akonadi::ItemCreateJob(fresh, collection(u"3"_s), this);
        AKVERIFYEXEC(create);

        // In the board's first stack.
        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("POST", board + u"/stacks/8/cards"_s, before).size(), 1, timeoutMs);
        QCOMPARE(bodyOf(requestsTo("POST", board + u"/stacks/8/cards"_s, before).constFirst()).value("title"_L1).toString(), u"Paint the fence"_s);
        QTRY_VERIFY_WITH_TIMEOUT(cardItem(u"13"_s).isValid(), timeoutMs);
        QCOMPARE(cardItem(u"13"_s).remoteRevision(), u"3:8:1766400800:sent"_s);
    }

    void deletesCards()
    {
        mServer.responses.insert(u"DELETE "_s + board + u"/stacks/8/cards/13"_s, json("{}"));
        const qsizetype before = mServer.requests.size();
        auto remove = new Akonadi::ItemDeleteJob(cardItem(u"13"_s), this);
        AKVERIFYEXEC(remove);
        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("DELETE", board + u"/stacks/8/cards/13"_s, before).size(), 1, timeoutMs);
    }

    void replaysOfflineChangesInOrder()
    {
        const QJsonObject wash = card(14, 8, u"Wash the car"_s, 1766400900, false);
        mServer.responses.insert(u"POST "_s + board + u"/stacks/8/cards"_s, json(toJson(wash)));
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/8/cards/14"_s, json(toJson(wash)));
        mServer.responses.insert(u"GET "_s + board + u"/stacks/8/cards/14"_s, json(toJson(wash)));
        const QJsonObject milk = card(11, 9, u"Buy milk and eggs"_s, 1766400700);
        mServer.responses.insert(u"PUT "_s + board + u"/stacks/9/cards/11"_s, json(toJson(milk)));
        // What a sync after going online finds.
        mServer.responses.insert(u"GET "_s + board + u"/stacks"_s, json(stacks({card(12, 8, u"Buy soy milk"_s, 1766400600), wash}, {milk})));

        Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(mInstance.identifier());
        instance.setIsOnline(false);
        QTRY_VERIFY_WITH_TIMEOUT(!Akonadi::AgentManager::self()->instance(mInstance.identifier()).isOnline(), timeoutMs);
        const qsizetype before = mServer.requests.size();

        // Both changes are kept while offline, a new card first, then an edit.
        KCalendarCore::Todo::Ptr todo(new KCalendarCore::Todo);
        todo->setSummary(u"Wash the car"_s);
        Akonadi::Item fresh(KCalendarCore::Todo::todoMimeType());
        fresh.setPayloadFromData(toICal(todo));
        auto create = new Akonadi::ItemCreateJob(fresh, collection(u"3"_s), this);
        AKVERIFYEXEC(create);
        Akonadi::Item item = cardItem(u"11"_s);
        auto edited = todoFromICal(item.payloadData());
        edited->setSummary(u"Buy milk and eggs"_s);
        item.setPayloadFromData(toICal(edited));
        auto modify = new Akonadi::ItemModifyJob(item, this);
        AKVERIFYEXEC(modify);
        QTest::qWait(1000);
        QCOMPARE(mServer.requests.size(), before);

        // Back online, they are sent in the order they were made.
        instance.setIsOnline(true);
        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("PUT", board + u"/stacks/9/cards/11"_s, before).size(), 1, timeoutMs);
        qsizetype created = -1;
        qsizetype changed = -1;
        for (qsizetype i = before; i < mServer.requests.size(); ++i) {
            const QByteArray request = mServer.requests.at(i).value("method") + ' ' + mServer.requests.at(i).value("path");
            if (created < 0 && request == "POST " + (board + u"/stacks/8/cards"_s).toLatin1()) {
                created = i;
            }
            if (changed < 0 && request == "PUT " + (board + u"/stacks/9/cards/11"_s).toLatin1()) {
                changed = i;
            }
        }
        QVERIFY(created >= 0);
        QVERIFY(created < changed);
        QTRY_VERIFY_WITH_TIMEOUT(cardItem(u"14"_s).isValid(), timeoutMs);
    }
};

QTEST_AKONADIMAIN(NextcloudDeckResourceTest)

#include "nextclouddeckresourcetest.moc"
