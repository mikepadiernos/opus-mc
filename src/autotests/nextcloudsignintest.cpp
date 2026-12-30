/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/nextcloudsignin.h"
#include "../../agents/feedresource/autotests/testfeedserver.h"

#include <QNetworkAccessManager>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace NextcloudSignIn = KMail::NextcloudSignIn;

namespace
{
const QByteArray capabilities =
    "{\"ocs\":{\"meta\":{\"status\":\"ok\"},\"data\":{\"version\":{\"major\":31,\"string\":\"31.0.4\"},\"capabilities\":{\"dav\":{\"chunking\":\"1.0\"},"
    "\"notes\":{\"api_version\":[\"0.2\",\"1.3\"],\"version\":\"4.11.0\"},\"deck\":{\"version\":\"1.14.2\",\"canCreateBoards\":true}}}}}";
}

class NextcloudSignInTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void acceptsOnlySecureServers()
    {
        QVERIFY(NextcloudSignIn::isSecure(QUrl(u"https://cloud.example.org"_s)));
        QVERIFY(NextcloudSignIn::isSecure(QUrl(u"http://localhost:8080"_s)));
        QVERIFY(NextcloudSignIn::isSecure(QUrl(u"http://127.0.0.1"_s)));
        QVERIFY(!NextcloudSignIn::isSecure(QUrl(u"http://cloud.example.org"_s)));
        QVERIFY(!NextcloudSignIn::isSecure(QUrl(u"ftp://cloud.example.org"_s)));
        QCOMPARE(NextcloudSignIn::normalizedServer(u" cloud.example.org/nextcloud/ "_s), QUrl(u"https://cloud.example.org/nextcloud"_s));
        QCOMPARE(NextcloudSignIn::normalizedServer(u"http://localhost:8080/"_s), QUrl(u"http://localhost:8080"_s));
        QVERIFY(NextcloudSignIn::normalizedServer(u"  "_s).isEmpty());
    }

    void readsCapabilities()
    {
        NextcloudSignIn::ServerInfo info;
        QVERIFY(NextcloudSignIn::parseCapabilities(capabilities, info));
        QCOMPARE(info.version, u"31.0.4"_s);
        QVERIFY(info.dav);
        QCOMPARE(info.notesVersion, u"0.2, 1.3"_s);
        QCOMPARE(info.deckVersion, u"1.14.2"_s);
        NextcloudSignIn::ServerInfo bare;
        QVERIFY(NextcloudSignIn::parseCapabilities("{\"ocs\":{\"data\":{\"version\":{\"string\":\"30.0.0\"},\"capabilities\":{}}}}", bare));
        QVERIFY(!bare.dav);
        QVERIFY(bare.notesVersion.isEmpty());
        QVERIFY(!NextcloudSignIn::parseCapabilities("<html>not nextcloud</html>", bare));
    }

    void offersTheServersServices()
    {
        NextcloudSignIn::ServerInfo info;
        QVERIFY(NextcloudSignIn::parseCapabilities(capabilities, info));
        const QList<NextcloudSignIn::Offer> offers = NextcloudSignIn::offers(info);
        QCOMPARE(offers.size(), 5);
        QCOMPARE(offers.at(0).service, NextcloudSignIn::Service::CalendarAndTasks);
        QVERIFY(offers.at(0).supported);
        QVERIFY(offers.at(1).supported);
        // No News app on this server.
        QCOMPARE(offers.at(2).service, NextcloudSignIn::Service::News);
        QVERIFY(!offers.at(2).onServer);
        QVERIFY(!offers.at(2).supported);
        QCOMPARE(offers.at(2).note, u"Not installed on the server"_s);
        // Notes and Deck are there and synced.
        QCOMPARE(offers.at(3).service, NextcloudSignIn::Service::Notes);
        QVERIFY(offers.at(3).onServer);
        QVERIFY(offers.at(3).supported);
        QCOMPARE(offers.at(4).service, NextcloudSignIn::Service::Deck);
        QVERIFY(offers.at(4).supported);
        QVERIFY(offers.at(4).note.isEmpty());
        info.newsVersion = u"25.3.0"_s;
        QVERIFY(NextcloudSignIn::offers(info).at(2).supported);
    }

    void namesTheDavSettings()
    {
        const QUrl server(u"https://cloud.example.org/nextcloud"_s);
        QCOMPARE(NextcloudSignIn::davUrl(server), u"https://cloud.example.org/nextcloud/remote.php/dav"_s);
        QCOMPARE(NextcloudSignIn::davRemoteUrls(server, u"mike"_s, true, true),
                 (QStringList{u"mike|CalDav|https://cloud.example.org/nextcloud/remote.php/dav"_s,
                              u"mike|CardDav|https://cloud.example.org/nextcloud/remote.php/dav"_s}));
        QCOMPARE(NextcloudSignIn::davRemoteUrls(server, u"mike"_s, false, true).size(), 1);
        QCOMPARE(NextcloudSignIn::davPasswordKey(u"https://c/remote.php/dav"_s, u"CalDav"_s, u"mike"_s), u"https://c/remote.php/dav,CalDav,mike"_s);
    }

    void signsInThroughTheBrowser()
    {
        TestFeedServer server;
        const QUrl base = server.url(u"/nextcloud"_s);
        server.responses.insert(u"POST /nextcloud/index.php/login/v2"_s,
                                {200,
                                 QStringLiteral("{\"poll\":{\"token\":\"t0k3n\",\"endpoint\":\"%1\"},\"login\":\"%2\"}")
                                     .arg(server.url(u"/nextcloud/login/v2/poll"_s).toString(), server.url(u"/nextcloud/login/v2/flow/abc"_s).toString())
                                     .toUtf8(),
                                 {}});
        QNetworkAccessManager network;
        NextcloudSignIn::LoginFlow flow(&network);
        flow.setPollInterval(20);
        QSignalSpy page(&flow, &NextcloudSignIn::LoginFlow::loginPageReady);
        QSignalSpy succeeded(&flow, &NextcloudSignIn::LoginFlow::succeeded);
        QSignalSpy failed(&flow, &NextcloudSignIn::LoginFlow::failed);
        flow.start(base);
        QTRY_COMPARE(page.count(), 1);
        QCOMPARE(page.at(0).at(0).toUrl(), server.url(u"/nextcloud/login/v2/flow/abc"_s));
        // Not signed in yet: the poll answers 404 and is asked again.
        QTRY_VERIFY(server.requests.size() >= 3);
        QVERIFY(succeeded.isEmpty());
        server.responses.insert(
            u"POST /nextcloud/login/v2/poll"_s,
            {200, QStringLiteral("{\"server\":\"%1\",\"loginName\":\"mike\",\"appPassword\":\"secret-app-password\"}").arg(base.toString()).toUtf8(), {}});
        QTRY_COMPARE(succeeded.count(), 1);
        QVERIFY(failed.isEmpty());
        const auto credentials = succeeded.at(0).at(0).value<NextcloudSignIn::Credentials>();
        QCOMPARE(credentials.server, base);
        QCOMPARE(credentials.user, u"mike"_s);
        QCOMPARE(credentials.appPassword, u"secret-app-password"_s);
        // The poll sent the token, and the start named the app.
        const auto &start = server.requests.constFirst();
        QCOMPARE(start.value("user-agent"), QByteArray("Opus MC"));
        QCOMPARE(server.requests.constLast().value("body"), QByteArray("token=t0k3n"));
    }

    void refusesInsecureServers()
    {
        QNetworkAccessManager network;
        NextcloudSignIn::LoginFlow flow(&network);
        QSignalSpy failed(&flow, &NextcloudSignIn::LoginFlow::failed);
        flow.start(QUrl(u"http://cloud.example.org"_s));
        QCOMPARE(failed.count(), 1);
        QVERIFY(failed.at(0).at(0).toString().contains(u"https"_s));
    }

    void reportsWhatIsNotNextcloud()
    {
        TestFeedServer server;
        server.responses.insert(u"POST /index.php/login/v2"_s, {200, "<html>a blog</html>", {}});
        QNetworkAccessManager network;
        NextcloudSignIn::LoginFlow flow(&network);
        QSignalSpy failed(&flow, &NextcloudSignIn::LoginFlow::failed);
        flow.start(server.url(QString()));
        QTRY_COMPARE(failed.count(), 1);
        QVERIFY(failed.at(0).at(0).toString().contains(u"Nextcloud server"_s));
    }

    void checksTheServer()
    {
        TestFeedServer server;
        server.responses.insert(u"GET /ocs/v2.php/cloud/capabilities?format=json"_s, {200, capabilities, {}});
        server.responses.insert(u"GET /index.php/apps/news/api/v1-3/version"_s, {200, "{\"version\":\"25.3.0\"}", {}});
        QNetworkAccessManager network;
        const NextcloudSignIn::Credentials credentials{server.url(QString()), u"mike"_s, u"secret"_s};
        QString error = u"unset"_s;
        NextcloudSignIn::ServerInfo info;
        NextcloudSignIn::checkServer(&network, credentials, this, [&](const QString &message, const NextcloudSignIn::ServerInfo &found) {
            error = message;
            info = found;
        });
        QTRY_VERIFY(error != u"unset"_s);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(info.version, u"31.0.4"_s);
        QCOMPARE(info.newsVersion, u"25.3.0"_s);
        QVERIFY(info.dav);
        // The app password goes only in the Authorization header, with the OCS header the API needs.
        const auto &request = server.requests.constFirst();
        QCOMPARE(request.value("authorization"), QByteArray("Basic ") + QByteArray("mike:secret").toBase64());
        QCOMPARE(request.value("ocs-apirequest"), QByteArray("true"));
        QVERIFY(!request.value("path").contains("secret"));

        // Without the News app, the rest is still offered.
        server.responses.remove(u"GET /index.php/apps/news/api/v1-3/version"_s);
        error = u"unset"_s;
        NextcloudSignIn::checkServer(&network, credentials, this, [&](const QString &message, const NextcloudSignIn::ServerInfo &found) {
            error = message;
            info = found;
        });
        QTRY_VERIFY(error != u"unset"_s);
        QVERIFY(error.isEmpty());
        QVERIFY(info.newsVersion.isEmpty());

        // Rejected credentials say so.
        server.responses.insert(u"GET /ocs/v2.php/cloud/capabilities?format=json"_s, {401, "{}", {}});
        error = u"unset"_s;
        NextcloudSignIn::checkServer(&network, credentials, this, [&](const QString &message, const NextcloudSignIn::ServerInfo &) {
            error = message;
        });
        QTRY_VERIFY(error != u"unset"_s);
        QVERIFY(error.contains(u"did not accept"_s));
    }
    void readsTheSignInOfADavAccount()
    {
        const QString dav = u"https://cloud.example.org/nc/remote.php/dav"_s;
        NextcloudSignIn::SignIn signIn = NextcloudSignIn::davSignIn({u"mike|CalDav|"_s + dav, u"mike|CardDav|"_s + dav + u'/'}, QString());
        QVERIFY(signIn.isValid());
        QCOMPARE(signIn.server, QUrl(u"https://cloud.example.org/nc"_s));
        QCOMPARE(signIn.user, u"mike"_s);
        QCOMPARE(signIn.davPasswordKeys, (QStringList{dav + u",CalDav,mike"_s, dav + u"/,CardDav,mike"_s}));
        // As the Accounts window sets it up.
        const QUrl server(u"https://cloud.example.org/nc/"_s);
        QVERIFY(NextcloudSignIn::davSignIn(NextcloudSignIn::davRemoteUrls(server, u"mike"_s, true, true), QString()).sameAs({server, u"mike"_s, {}}));
        QCOMPARE(NextcloudSignIn::davSignIn({u"$default$|CalDav|"_s + dav}, u"anna"_s).user, u"anna"_s);

        // Not a Nextcloud sign-in: another DAV server, two users, or no address.
        QVERIFY(!NextcloudSignIn::davSignIn({u"mike|CalDav|https://dav.example.org/caldav"_s}, QString()).isValid());
        QVERIFY(!NextcloudSignIn::davSignIn({u"mike|CalDav|"_s + dav, u"anna|CardDav|"_s + dav}, QString()).isValid());
        QVERIFY(!NextcloudSignIn::davSignIn({}, QString()).isValid());
        QVERIFY(!NextcloudSignIn::davSignIn({u"broken"_s}, QString()).isValid());
        QVERIFY(!signIn.sameAs({QUrl(u"https://cloud.example.org/nc"_s), u"anna"_s, {}}));
    }

    void revokesTheAppPassword()
    {
        TestFeedServer server;
        server.responses.insert(u"DELETE /ocs/v2.php/core/apppassword"_s, {200, "{\"ocs\":{\"data\":[]}}", {}});
        QNetworkAccessManager network;
        const NextcloudSignIn::Credentials credentials{server.url(QString()), u"mike"_s, u"secret"_s};
        QString error = u"unset"_s;
        NextcloudSignIn::revokeAppPassword(&network, credentials, this, [&](const QString &message) {
            error = message;
        });
        QTRY_VERIFY(error != u"unset"_s);
        QVERIFY2(error.isEmpty(), qPrintable(error));
        const auto &request = server.requests.constLast();
        QCOMPARE(request.value("method"), QByteArray("DELETE"));
        QCOMPARE(request.value("authorization"), QByteArray("Basic ") + QByteArray("mike:secret").toBase64());
        QCOMPARE(request.value("ocs-apirequest"), QByteArray("true"));

        // Already revoked, or another failure, says why.
        server.responses.insert(u"DELETE /ocs/v2.php/core/apppassword"_s, {401, "{}", {}});
        error = u"unset"_s;
        NextcloudSignIn::revokeAppPassword(&network, credentials, this, [&](const QString &message) {
            error = message;
        });
        QTRY_VERIFY(error != u"unset"_s);
        QVERIFY(error.contains(u"did not accept"_s));

        // Never over plain http to another computer.
        const int requests = server.requests.size();
        error = u"unset"_s;
        NextcloudSignIn::revokeAppPassword(&network, {QUrl(u"http://cloud.example.org"_s), u"mike"_s, u"secret"_s}, this, [&](const QString &message) {
            error = message;
        });
        QVERIFY(error.contains(u"https"_s));
        QCOMPARE(server.requests.size(), requests);
    }
};

QTEST_GUILESS_MAIN(NextcloudSignInTest)

#include "nextcloudsignintest.moc"
