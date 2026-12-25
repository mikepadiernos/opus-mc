/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../nextcloudnotesclient.h"
#include "../../feedresource/autotests/testfeedserver.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace OpusMC::NextcloudNotes;

namespace
{
constexpr int waitMs = 10000;
const QString api = u"/index.php/apps/notes/api/v1"_s;

const QByteArray noteJson =
    "{\"id\":7,\"etag\":\"e7\",\"readonly\":false,\"content\":\"# Groceries\\n\\n- milk\",\"title\":\"Groceries\",\"category\":\"Home/Errands\","
    "\"favorite\":true,\"modified\":1766400000,\"internalPath\":\"Notes/Home/Errands/Groceries.md\",\"error\":false,\"errorType\":\"\"}";
const QByteArray notesJson = "[" + noteJson
    + ",{\"id\":8},{\"id\":9,\"etag\":\"e9\",\"readonly\":true,\"title\":\"Shared\",\"category\":\"\",\"favorite\":false,\"modified\":1766300000}]";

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

class NextcloudNotesClientTest : public QObject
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
        Error result;
        bool called = false;
        client.notes({}, true, [&](const Error &error, const QList<Note> &) {
            result = error;
            called = true;
        });
        QVERIFY(called);
        QCOMPARE(result.kind, Error::Kind::Insecure);
    }

    void apiBaseKeepsSubdirectories()
    {
        QCOMPARE(Client::apiBase(QUrl(u"https://cloud.example.org"_s)), QUrl(u"https://cloud.example.org/index.php/apps/notes/api/v1"_s));
        QCOMPARE(Client::apiBase(QUrl(u"https://example.org/nextcloud/"_s)), QUrl(u"https://example.org/nextcloud/index.php/apps/notes/api/v1"_s));
    }

    void parsesNotes()
    {
        const auto notes = parseNotes(notesJson);
        QVERIFY(notes);
        QCOMPARE(notes->size(), 3);
        const Note &groceries = notes->at(0);
        QCOMPARE(groceries.id, 7);
        QCOMPARE(groceries.etag, u"e7"_s);
        QCOMPARE(groceries.content, u"# Groceries\n\n- milk"_s);
        QCOMPARE(groceries.title, u"Groceries"_s);
        QCOMPARE(groceries.category, u"Home/Errands"_s);
        QVERIFY(groceries.favorite);
        QVERIFY(!groceries.readOnly);
        QVERIFY(!groceries.pruned);
        QCOMPARE(groceries.modified, QDateTime::fromSecsSinceEpoch(1766400000, QTimeZone::UTC));
        // Unchanged since the given time: only the id.
        QVERIFY(notes->at(1).pruned);
        QCOMPARE(notes->at(1).id, 8);
        QVERIFY(notes->at(2).readOnly);
        QVERIFY(notes->at(2).content.isEmpty());

        QVERIFY(!parseNotes("{}"));
        QVERIFY(!parseNotes("[{\"title\":\"no id\"}]"));
        QVERIFY(!parseNote("[]"));
        QCOMPARE(parseSettings("{\"notesPath\":\"Notes\",\"fileSuffix\":\".md\"}")->notesPath, u"Notes"_s);
        QVERIFY(!parseSettings("{}"));
    }

    void listsNotesWithCredentialsInTheHeaderOnly()
    {
        TestFeedServer server;
        server.responses.insert(api + u"/notes?exclude=content&pruneBefore=1766300000"_s, json(notesJson));
        Client client(accountFor(server));
        QList<Note> notes;
        run([&](auto finished) {
            client.notes(QDateTime::fromSecsSinceEpoch(1766300000, QTimeZone::UTC), false, [&, finished](const Error &error, const QList<Note> &value) {
                QVERIFY(!error);
                notes = value;
                finished();
            });
        });
        QCOMPARE(notes.size(), 3);
        const auto &request = server.requests.constFirst();
        QCOMPARE(request.value("method"), QByteArray("GET"));
        QCOMPARE(request.value("authorization"), QByteArray("Basic ") + QByteArray("alice:app-pass-word").toBase64());
        QVERIFY(!request.value("path").contains("app-pass-word"));
        QCOMPARE(request.value("ocs-apirequest"), QByteArray("true"));
    }

    void createsUpdatesAndDeletes()
    {
        TestFeedServer server;
        server.responses.insert(u"POST "_s + api + u"/notes"_s, json(noteJson));
        server.responses.insert(u"PUT "_s + api + u"/notes/7"_s, json(noteJson));
        server.responses.insert(u"DELETE "_s + api + u"/notes/7"_s, json("[]"));
        Client client(accountFor(server));

        Note draft;
        draft.content = u"# Groceries\n\n- milk"_s;
        draft.category = u"Home/Errands"_s;
        draft.favorite = true;
        Note created;
        run([&](auto finished) {
            client.createNote(draft, [&, finished](const Error &error, const Note &note) {
                QVERIFY(!error);
                created = note;
                finished();
            });
        });
        QCOMPARE(created.id, 7);
        QCOMPARE(server.requests.at(0).value("method"), QByteArray("POST"));
        const QJsonObject sent = bodyOf(server.requests.at(0));
        QCOMPARE(sent.value("content"_L1).toString(), draft.content);
        QCOMPARE(sent.value("category"_L1).toString(), u"Home/Errands"_s);
        QVERIFY(sent.value("favorite"_L1).toBool());
        QVERIFY(!server.requests.at(0).contains("if-match"));

        // An update says which version it changes.
        run([&](auto finished) {
            client.updateNote(created, [finished](const Error &error, const Note &) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(server.requests.at(1).value("method"), QByteArray("PUT"));
        QCOMPARE(server.requests.at(1).value("if-match"), QByteArray("\"e7\""));
        // The favorite is left as Nextcloud has it.
        QVERIFY(!bodyOf(server.requests.at(1)).contains("favorite"_L1));
        QCOMPARE(bodyOf(server.requests.at(1)).value("category"_L1).toString(), u"Home/Errands"_s);

        run([&](auto finished) {
            client.deleteNote(7, [finished](const Error &error) {
                QVERIFY(!error);
                finished();
            });
        });
        QCOMPARE(server.requests.at(2).value("method"), QByteArray("DELETE"));
    }

    void errorsAreClassified_data()
    {
        QTest::addColumn<QString>("path");
        QTest::addColumn<int>("status");
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<int>("kind");
        QTest::newRow("unauthorized") << u"/notes"_s << 401 << QByteArray("{}") << int(Error::Kind::Unauthorized);
        QTest::newRow("no notes app") << u"/notes"_s << 404 << QByteArray("not found") << int(Error::Kind::NotesMissing);
        QTest::newRow("note gone") << u"/notes/7"_s << 404 << QByteArray("{}") << int(Error::Kind::NotFound);
        QTest::newRow("changed elsewhere") << u"/notes/7"_s << 412 << QByteArray("{}") << int(Error::Kind::Conflict);
        QTest::newRow("read-only") << u"/notes/7"_s << 403 << QByteArray("{\"message\":\"read only\"}") << int(Error::Kind::Rejected);
        QTest::newRow("redirect") << u"/notes"_s << 301 << QByteArray() << int(Error::Kind::Redirected);
        QTest::newRow("server error") << u"/notes"_s << 500 << QByteArray("boom") << int(Error::Kind::Server);
        QTest::newRow("not json") << u"/notes"_s << 200 << QByteArray("<html>") << int(Error::Kind::InvalidResponse);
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
        Error result;
        run([&](auto finished) {
            const auto report = [&, finished](const Error &error) {
                result = error;
                finished();
            };
            if (path == "/notes"_L1) {
                client.notes({}, true, [report](const Error &error, const QList<Note> &) {
                    report(error);
                });
            } else {
                Note note;
                note.id = 7;
                note.etag = u"old"_s;
                client.updateNote(note, [report](const Error &error, const Note &) {
                    report(error);
                });
            }
        });
        QCOMPARE(int(result.kind), kind);
        QCOMPARE(result.httpStatus, status == 200 ? 200 : status);
        QVERIFY(!result.message.isEmpty());
    }

    void unreachableServersAreReported()
    {
        quint16 port = 0;
        {
            TestFeedServer closed;
            port = closed.serverPort();
        }
        Client client({QUrl(u"http://127.0.0.1:%1"_s.arg(port)), u"alice"_s, u"secret"_s});
        Error result;
        run([&](auto finished) {
            client.settings([&, finished](const Error &error, const Settings &) {
                result = error;
                finished();
            });
        });
        QCOMPARE(result.kind, Error::Kind::Unreachable);
    }
};

QTEST_GUILESS_MAIN(NextcloudNotesClientTest)
#include "nextcloudnotesclienttest.moc"
