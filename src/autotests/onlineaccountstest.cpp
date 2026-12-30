/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/onlineaccounts.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace OnlineAccounts = KMail::OnlineAccounts;

class OnlineAccountsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void readsNextcloudAndOwncloudEntries()
    {
        const auto nextcloud = OnlineAccounts::entryFrom(4, u"nextcloud"_s, u" mike "_s, u"https://cloud.example.org/nextcloud/"_s);
        QVERIFY(nextcloud);
        QCOMPARE(nextcloud->id, 4u);
        QCOMPARE(nextcloud->provider, u"nextcloud"_s);
        QCOMPARE(nextcloud->server, QUrl(u"https://cloud.example.org/nextcloud"_s));
        QCOMPARE(nextcloud->user, u"mike"_s);
        QCOMPARE(nextcloud->displayName(), u"mike on cloud.example.org (Nextcloud)"_s);

        // KDE's ownCloud provider is offered too, and an address without a scheme is https.
        const auto owncloud = OnlineAccounts::entryFrom(5, u"ownCloud"_s, QString(), u"files.example.org"_s);
        QVERIFY(owncloud);
        QCOMPARE(owncloud->server, QUrl(u"https://files.example.org"_s));
        QCOMPARE(owncloud->displayName(), u"files.example.org (ownCloud)"_s);
    }

    void skipsOtherAndUnsafeEntries()
    {
        QVERIFY(!OnlineAccounts::entryFrom(1, u"google"_s, u"mike"_s, u"https://www.google.com"_s));
        // The password would travel unencrypted.
        QVERIFY(!OnlineAccounts::entryFrom(2, u"nextcloud"_s, u"mike"_s, u"http://cloud.example.org"_s));
        QVERIFY(!OnlineAccounts::entryFrom(3, u"nextcloud"_s, u"mike"_s, QString()));
        QVERIFY(OnlineAccounts::entryFrom(6, u"nextcloud"_s, u"mike"_s, u"http://localhost:8080"_s));
    }

    void buildsWithoutOnlineAccounts()
    {
        // This test is built without KAccounts, as Opus MC is when it is missing.
        QVERIFY(!OnlineAccounts::isAvailable());
        QVERIFY(OnlineAccounts::nextcloudEntries().isEmpty());
        QString error;
        bool called = false;
        OnlineAccounts::credentials({}, this, [&](const QString &message, const KMail::NextcloudSignIn::Credentials &) {
            error = message;
            called = true;
        });
        QVERIFY(called);
        QVERIFY(!error.isEmpty());
    }
};

QTEST_GUILESS_MAIN(OnlineAccountsTest)
#include "onlineaccountstest.moc"
