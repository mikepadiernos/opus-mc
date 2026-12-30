/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/nextcloudaccountdialog.h"
#include "../../agents/feedresource/autotests/testfeedserver.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::NextcloudAccountDialog;
namespace NextcloudSignIn = KMail::NextcloudSignIn;

class NextcloudAccountDialogTest : public QObject
{
    Q_OBJECT

    static QPushButton *addButton(const NextcloudAccountDialog &dialog)
    {
        return dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
    }

    /** Answers a sign-in as "mike" on a server with CalDAV, CardDAV, News, and Deck. */
    static void serveSignIn(TestFeedServer &server)
    {
        server.responses.insert(u"POST /index.php/login/v2"_s,
                                {200,
                                 QStringLiteral("{\"poll\":{\"token\":\"t\",\"endpoint\":\"%1\"},\"login\":\"%2\"}")
                                     .arg(server.url(u"/login/v2/poll"_s).toString(), server.url(u"/login/v2/flow/x"_s).toString())
                                     .toUtf8(),
                                 {}});
        server.responses.insert(
            u"POST /login/v2/poll"_s,
            {200,
             QStringLiteral("{\"server\":\"%1\",\"loginName\":\"mike\",\"appPassword\":\"app-pass\"}").arg(server.url(QString()).toString()).toUtf8(),
             {}});
        server.responses.insert(
            u"GET /ocs/v2.php/cloud/capabilities?format=json"_s,
            {200, "{\"ocs\":{\"data\":{\"version\":{\"string\":\"31.0.4\"},\"capabilities\":{\"dav\":{},\"deck\":{\"version\":\"1.14.2\"}}}}}", {}});
        server.responses.insert(u"GET /index.php/apps/news/api/v1-3/version"_s, {200, "{\"version\":\"25.3.0\"}", {}});
    }

private Q_SLOTS:
    void signsInAndOffersTheServices()
    {
        TestFeedServer server;
        serveSignIn(server);

        QNetworkAccessManager network;
        NextcloudAccountDialog dialog(nullptr, &network);
        QList<QUrl> opened;
        dialog.setOpenUrl([&opened](const QUrl &url) {
            opened.append(url);
        });
        dialog.setPollInterval(20);
        auto address = dialog.findChild<QLineEdit *>(u"nextcloudServer"_s);
        auto signIn = dialog.findChild<QPushButton *>(u"nextcloudSignIn"_s);
        auto services = dialog.findChild<QListWidget *>(u"nextcloudServices"_s);
        QVERIFY(!signIn->isEnabled());
        QVERIFY(!addButton(dialog)->isEnabled());

        address->setText(server.url(QString()).toString());
        QVERIFY(signIn->isEnabled());
        signIn->click();
        QTRY_COMPARE(opened.size(), 1);
        QCOMPARE(opened.constFirst(), server.url(u"/login/v2/flow/x"_s));
        QTRY_COMPARE(services->count(), 5);
        QVERIFY(addButton(dialog)->isEnabled());
        QCOMPARE(dialog.credentials().user, u"mike"_s);
        QVERIFY(dialog.findChild<QLabel *>(u"nextcloudStatus"_s)->text().contains(u"31.0.4"_s));

        // Calendar and Tasks, Contacts, News, and Deck start chosen; Notes is not on the server.
        QCOMPARE(dialog.chosenServices(),
                 (QSet<NextcloudSignIn::Service>{NextcloudSignIn::Service::CalendarAndTasks,
                                                 NextcloudSignIn::Service::Contacts,
                                                 NextcloudSignIn::Service::News,
                                                 NextcloudSignIn::Service::Deck}));
        QVERIFY(!(services->item(3)->flags() & Qt::ItemIsEnabled));
        QVERIFY(services->item(4)->flags() & Qt::ItemIsEnabled);

        // The user can untick any; with none left there is nothing to add.
        services->item(2)->setCheckState(Qt::Unchecked);
        services->item(4)->setCheckState(Qt::Unchecked);
        QCOMPARE(dialog.chosenServices().size(), 2);
        services->item(0)->setCheckState(Qt::Unchecked);
        services->item(1)->setCheckState(Qt::Unchecked);
        QVERIFY(!addButton(dialog)->isEnabled());
        services->item(1)->setCheckState(Qt::Checked);
        QVERIFY(addButton(dialog)->isEnabled());

        // Another address needs another sign-in.
        address->setText(u"other.example.org"_s);
        QVERIFY(!addButton(dialog)->isEnabled());
        QVERIFY(dialog.credentials().appPassword.isEmpty());
        QVERIFY(services->isHidden());
    }

    void listsServicesThisInstallationCannotSetUp()
    {
        TestFeedServer server;
        serveSignIn(server);
        QNetworkAccessManager network;
        NextcloudAccountDialog dialog(nullptr, &network);
        dialog.setOpenUrl([](const QUrl &) { });
        dialog.setPollInterval(20);
        dialog.setUnavailable(NextcloudSignIn::Service::News, u"Needs the Nextcloud News resource"_s);
        dialog.setUnavailable(NextcloudSignIn::Service::Deck, u"Needs the Nextcloud Deck resource"_s);
        dialog.findChild<QLineEdit *>(u"nextcloudServer"_s)->setText(server.url(QString()).toString());
        dialog.findChild<QPushButton *>(u"nextcloudSignIn"_s)->click();
        auto services = dialog.findChild<QListWidget *>(u"nextcloudServices"_s);
        QTRY_COMPARE(services->count(), 5);
        QCOMPARE(dialog.chosenServices(), (QSet<NextcloudSignIn::Service>{NextcloudSignIn::Service::CalendarAndTasks, NextcloudSignIn::Service::Contacts}));
        QVERIFY(!(services->item(2)->flags() & Qt::ItemIsEnabled));
        QVERIFY(services->item(2)->text().contains(u"Needs the Nextcloud News resource"_s));
    }

    void usesAGivenSignIn()
    {
        TestFeedServer server;
        serveSignIn(server);
        QNetworkAccessManager network;
        NextcloudAccountDialog dialog(nullptr, &network);
        QList<QUrl> opened;
        dialog.setOpenUrl([&opened](const QUrl &url) {
            opened.append(url);
        });
        QUrl address = server.url(QString());
        address.setPath(QString());
        // Such as an account from KDE Online Accounts.
        dialog.useSignIn({address, u"mike"_s, u"desktop-pass"_s});
        auto services = dialog.findChild<QListWidget *>(u"nextcloudServices"_s);
        QTRY_COMPARE(services->count(), 5);

        // No sign-in in the browser: the server is checked with the given password.
        QVERIFY(opened.isEmpty());
        for (const auto &request : std::as_const(server.requests)) {
            QVERIFY(!request.value("path").contains("login"));
        }
        QCOMPARE(server.requests.constFirst().value("authorization"), QByteArray("Basic ") + QByteArray("mike:desktop-pass").toBase64());
        QVERIFY(!dialog.findChild<QLineEdit *>(u"nextcloudServer"_s)->isEnabled());
        QVERIFY(dialog.findChild<QPushButton *>(u"nextcloudSignIn"_s)->isHidden());
        QVERIFY(addButton(dialog)->isEnabled());
        QCOMPARE(dialog.credentials().appPassword, u"desktop-pass"_s);
    }

    void reportsARefusedSignIn()
    {
        QNetworkAccessManager network;
        NextcloudAccountDialog dialog(nullptr, &network);
        auto address = dialog.findChild<QLineEdit *>(u"nextcloudServer"_s);
        address->setText(u"http://cloud.example.org"_s);
        dialog.findChild<QPushButton *>(u"nextcloudSignIn"_s)->click();
        QVERIFY(dialog.findChild<QLabel *>(u"nextcloudStatus"_s)->text().contains(u"https"_s));
        QVERIFY(address->isEnabled());
        QVERIFY(!addButton(dialog)->isEnabled());
    }
};

QTEST_MAIN(NextcloudAccountDialogTest)

#include "nextcloudaccountdialogtest.moc"
