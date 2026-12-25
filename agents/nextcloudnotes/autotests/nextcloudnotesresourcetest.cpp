/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../../feedresource/autotests/testfeedserver.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentInstanceCreateJob>
#include <Akonadi/AgentManager>
#include <Akonadi/CollectionCreateJob>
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
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int timeoutMs = 30000;
const QString api = u"/index.php/apps/notes/api/v1"_s;
const QString listing = api + u"/notes?exclude=content"_s;

TestFeedServer::Response json(const QByteArray &body, int status = 200)
{
    return {status, body, {{"Content-Type", "application/json"}}};
}

QByteArray note(int id, const QByteArray &etag, const QByteArray &title, const QByteArray &category, const QByteArray &content = {})
{
    QJsonObject object{
        {u"id"_s, id},
        {u"etag"_s, QString::fromUtf8(etag)},
        {u"readonly"_s, false},
        {u"title"_s, QString::fromUtf8(title)},
        {u"category"_s, QString::fromUtf8(category)},
        {u"favorite"_s, false},
        {u"modified"_s, 1766400000},
    };
    if (!content.isNull()) {
        object.insert(u"content"_s, QString::fromUtf8(content));
    }
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}
} // namespace

class NextcloudNotesResourceTest : public QObject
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

    void serveList(const QList<QByteArray> &notes)
    {
        mServer.responses.insert(listing, json("[" + notes.join(',') + "]"));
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

    Akonadi::Item::List notesIn(const QString &collectionRemoteId)
    {
        const Akonadi::Collection folder = collection(collectionRemoteId);
        if (!folder.isValid()) {
            return {};
        }
        auto job = new Akonadi::ItemFetchJob(folder, this);
        job->fetchScope().fetchFullPayload(true);
        return job->exec() ? job->items() : Akonadi::Item::List{};
    }

    Akonadi::Item noteNamed(const QString &collectionRemoteId, const QString &remoteId)
    {
        const auto items = notesIn(collectionRemoteId);
        for (const Akonadi::Item &candidate : items) {
            if (candidate.remoteId() == remoteId) {
                return candidate;
            }
        }
        return {};
    }

    /** The requests received for @p method and @p path since @p from. */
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

    static QJsonObject bodyOf(const QHash<QByteArray, QByteArray> &request)
    {
        return QJsonDocument::fromJson(request.value("body")).object();
    }

    void syncEverything()
    {
        mInstance.synchronize();
    }

private Q_SLOTS:
    void initTestCase()
    {
        AkonadiTest::checkTestIsIsolated();
        serveList({note(7, "e7", "Groceries", "Home/Errands"), note(9, "e9", "Ideas", "")});
        mServer.responses.insert(u"GET "_s + api + u"/notes/7"_s, json(note(7, "e7", "Groceries", "Home/Errands", "# Groceries\n\n- milk")));
        mServer.responses.insert(u"GET "_s + api + u"/notes/9"_s, json(note(9, "e9", "Ideas", "", "Ideas\n\nA note without a heading")));

        auto create = new Akonadi::AgentInstanceCreateJob(u"akonadi_opusmc_nextcloud_notes_resource"_s, this);
        AKVERIFYEXEC(create);
        mInstance = create->instance();

        QDBusInterface account(Akonadi::ServerManager::agentServiceName(Akonadi::ServerManager::Resource, mInstance.identifier()),
                               u"/NextcloudNotes"_s,
                               u"org.kde.opusmc.NextcloudNotes"_s);
        QTRY_VERIFY_WITH_TIMEOUT(account.isValid(), timeoutMs);
        const QDBusReply<void> reply = account.call(u"configureAccount"_s, serverAddress(), u"alice"_s, u"app-password"_s);
        QVERIFY2(reply.isValid(), qPrintable(reply.error().message()));
    }

    void downloadsEveryNote()
    {
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"Home/Errands"_s).isValid(), timeoutMs);
        const Akonadi::Collection root = collection(u"/"_s);
        QVERIFY(root.isValid());
        QVERIFY(root.contentMimeTypes().contains(u"text/markdown"_s));
        const Akonadi::Collection home = collection(u"Home"_s);
        QCOMPARE(home.parentCollection().id(), root.id());
        QCOMPARE(collection(u"Home/Errands"_s).parentCollection().id(), home.id());
        QCOMPARE(collection(u"Home/Errands"_s).name(), u"Errands"_s);

        syncEverything();
        QTRY_VERIFY_WITH_TIMEOUT(noteNamed(u"Home/Errands"_s, u"Home/Errands/Groceries.md"_s).isValid(), timeoutMs);
        const Akonadi::Item groceries = noteNamed(u"Home/Errands"_s, u"Home/Errands/Groceries.md"_s);
        QCOMPARE(groceries.payloadData(), QByteArray("# Groceries\n\n- milk"));
        QCOMPARE(groceries.remoteRevision(), u"7:e7"_s);
        QTRY_VERIFY_WITH_TIMEOUT(noteNamed(u"/"_s, u"Ideas.md"_s).isValid(), timeoutMs);

        // A second sync with nothing changed downloads no note again.
        const qsizetype before = mServer.requests.size();
        syncEverything();
        QTRY_VERIFY_WITH_TIMEOUT(!requestsTo("GET", u"/notes?exclude=content"_s, before).isEmpty(), timeoutMs);
        QTest::qWait(1000);
        QVERIFY(requestsTo("GET", u"/notes/7"_s, before).isEmpty());
    }

    void sendsChangesWithTheirETag()
    {
        Akonadi::Item groceries = noteNamed(u"Home/Errands"_s, u"Home/Errands/Groceries.md"_s);
        QVERIFY(groceries.isValid());
        mServer.responses.insert(u"PUT "_s + api + u"/notes/7"_s, json(note(7, "e7b", "Groceries", "Home/Errands", "# Groceries\n\n- milk\n- eggs")));
        const qsizetype before = mServer.requests.size();
        groceries.setPayloadFromData("# Groceries\n\n- milk\n- eggs");
        auto modify = new Akonadi::ItemModifyJob(groceries, this);
        AKVERIFYEXEC(modify);

        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("PUT", u"/notes/7"_s, before).size(), 1, timeoutMs);
        const auto request = requestsTo("PUT", u"/notes/7"_s, before).constFirst();
        QCOMPARE(request.value("if-match"), QByteArray("\"e7\""));
        QCOMPARE(bodyOf(request).value("content"_L1).toString(), u"# Groceries\n\n- milk\n- eggs"_s);
        QCOMPARE(bodyOf(request).value("category"_L1).toString(), u"Home/Errands"_s);
        QTRY_COMPARE_WITH_TIMEOUT(noteNamed(u"Home/Errands"_s, u"Home/Errands/Groceries.md"_s).remoteRevision(), u"7:e7b"_s, timeoutMs);
    }

    void conflictsKeepBothVersions()
    {
        // Someone else changed the note on the server; this edit is based on the old version.
        mServer.responses.insert(u"PUT "_s + api + u"/notes/7"_s, json("{}", 412));
        mServer.responses.insert(u"POST "_s + api + u"/notes"_s, json(note(11, "e11", "Groceries (copy)", "Home/Errands", "# Groceries\n\n- bread")));
        serveList({note(7, "e7c", "Groceries", "Home/Errands"), note(9, "e9", "Ideas", ""), note(11, "e11", "Groceries (copy)", "Home/Errands")});
        mServer.responses.insert(u"GET "_s + api + u"/notes/7"_s, json(note(7, "e7c", "Groceries", "Home/Errands", "# Groceries\n\n- milk\n- butter")));
        mServer.responses.insert(u"GET "_s + api + u"/notes/11"_s, json(note(11, "e11", "Groceries (copy)", "Home/Errands", "# Groceries\n\n- bread")));

        Akonadi::Item groceries = noteNamed(u"Home/Errands"_s, u"Home/Errands/Groceries.md"_s);
        const qsizetype before = mServer.requests.size();
        groceries.setPayloadFromData("# Groceries\n\n- bread");
        auto modify = new Akonadi::ItemModifyJob(groceries, this);
        AKVERIFYEXEC(modify);

        // This version is saved as a new note, and the server's comes back.
        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("POST", u"/notes"_s, before).size(), 1, timeoutMs);
        QCOMPARE(bodyOf(requestsTo("POST", u"/notes"_s, before).constFirst()).value("content"_L1).toString(), u"# Groceries\n\n- bread"_s);
        QTRY_COMPARE_WITH_TIMEOUT(noteNamed(u"Home/Errands"_s, u"Home/Errands/Groceries.md"_s).payloadData(),
                                  QByteArray("# Groceries\n\n- milk\n- butter"),
                                  timeoutMs);
        QTRY_VERIFY_WITH_TIMEOUT(noteNamed(u"Home/Errands"_s, u"Home/Errands/Groceries (copy).md"_s).isValid(), timeoutMs);
    }

    void createsNotesInTheirCategory()
    {
        mServer.responses.insert(u"POST "_s + api + u"/notes"_s, json(note(12, "e12", "Paint", "Home", "# Paint\n\nThe fence")));
        serveList({note(7, "e7c", "Groceries", "Home/Errands"),
                   note(9, "e9", "Ideas", ""),
                   note(11, "e11", "Groceries (copy)", "Home/Errands"),
                   note(12, "e12", "Paint", "Home")});
        const qsizetype before = mServer.requests.size();
        Akonadi::Item fresh(u"text/markdown"_s);
        fresh.setPayloadFromData("# Paint\n\nThe fence");
        auto create = new Akonadi::ItemCreateJob(fresh, collection(u"Home"_s), this);
        AKVERIFYEXEC(create);

        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("POST", u"/notes"_s, before).size(), 1, timeoutMs);
        QCOMPARE(bodyOf(requestsTo("POST", u"/notes"_s, before).constFirst()).value("category"_L1).toString(), u"Home"_s);
        QTRY_VERIFY_WITH_TIMEOUT(noteNamed(u"Home"_s, u"Home/Paint.md"_s).isValid(), timeoutMs);
        QCOMPARE(noteNamed(u"Home"_s, u"Home/Paint.md"_s).remoteRevision(), u"12:e12"_s);
    }

    void deletesNotes()
    {
        mServer.responses.insert(u"DELETE "_s + api + u"/notes/12"_s, json("[]"));
        serveList({note(7, "e7c", "Groceries", "Home/Errands"), note(9, "e9", "Ideas", ""), note(11, "e11", "Groceries (copy)", "Home/Errands")});
        const qsizetype before = mServer.requests.size();
        auto remove = new Akonadi::ItemDeleteJob(noteNamed(u"Home"_s, u"Home/Paint.md"_s), this);
        AKVERIFYEXEC(remove);
        QTRY_COMPARE_WITH_TIMEOUT(requestsTo("DELETE", u"/notes/12"_s, before).size(), 1, timeoutMs);
    }

    void emptyCategoriesAreKept()
    {
        Akonadi::Collection folder;
        folder.setParentCollection(collection(u"/"_s));
        folder.setName(u"Projects"_s);
        auto create = new Akonadi::CollectionCreateJob(folder, this);
        AKVERIFYEXEC(create);
        QTRY_VERIFY_WITH_TIMEOUT(collection(u"Projects"_s).isValid(), timeoutMs);

        // The server lists no such category, as it holds no note yet.
        Akonadi::AgentManager::self()->instance(mInstance.identifier()).synchronizeCollectionTree();
        QTest::qWait(2000);
        QVERIFY(collection(u"Projects"_s).isValid());
    }
};

QTEST_AKONADIMAIN(NextcloudNotesResourceTest)

#include "nextcloudnotesresourcetest.moc"
