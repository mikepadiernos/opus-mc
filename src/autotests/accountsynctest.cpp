/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/accountsync.h"

#include <KConfigGroup>

#include <QLocale>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::AccountSyncTracker;
using Status = AccountSyncTracker::Status;

class AccountSyncTest : public QObject
{
    Q_OBJECT

    QTemporaryDir mDir;

    KSharedConfig::Ptr config(const QString &name = u"opusrc"_s) const
    {
        return KSharedConfig::openConfig(mDir.filePath(name), KConfig::SimpleConfig);
    }

    static QDateTime at(int day, int hour, int minute)
    {
        return QDateTime(QDate(2026, 12, day), QTime(hour, minute));
    }

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(mDir.isValid());
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

    void refusedSignInsAreRecognized()
    {
        for (const QString &message :
             {u"Authentication failed"_s,
              u"Could not connect to the IMAP-server imap.example.com.\nLogin failed, server replied: [AUTHENTICATIONFAILED] Invalid credentials"_s,
              u"Invalid username/password"_s,
              u"Could not read the password: user rejected wallet access"_s,
              u"The server did not accept the user name and app password. Sign in again to get a new one."_s,
              u"Account has been logged out."_s,
              u"401 Unauthorized"_s,
              u"Token has expired or been revoked: invalid_grant"_s}) {
            QVERIFY2(AccountSyncTracker::isSignInFailure(message), qPrintable(message));
        }
        for (const QString &message : {QString(),
                                       u"Server unreachable"_s,
                                       u"Connection refused"_s,
                                       u"Unable to retrieve collections: The server returned 500 Internal Server Error"_s,
                                       u"Port 4010 is closed"_s,
                                       u"Fetching messages"_s}) {
            QVERIFY2(!AccountSyncTracker::isSignInFailure(message), qPrintable(message));
        }
    }

    void aFinishedSyncIsKeptOnThisComputer()
    {
        const KSharedConfig::Ptr settings = config(u"finished"_s);
        {
            AccountSyncTracker tracker(settings);
            QSignalSpy changed(&tracker, &AccountSyncTracker::changed);
            // Finding an account idle is not a sync.
            tracker.update(u"imap_0"_s, u"Work"_s, Status::Idle, u"Ready"_s, -1, true, at(29, 9, 0));
            QVERIFY(!tracker.lastSynced(u"imap_0"_s).isValid());

            tracker.update(u"imap_0"_s, u"Work"_s, Status::Running, u"Fetching mail"_s, 45, true, at(29, 10, 40));
            QCOMPARE(tracker.syncingAccounts().size(), 1);
            QCOMPARE(tracker.account(u"imap_0"_s).progress, 45);
            QCOMPARE(AccountSyncTracker::progressText(tracker.account(u"imap_0"_s)), u"45%, Fetching mail"_s);

            tracker.update(u"imap_0"_s, u"Work"_s, Status::Idle, u"Ready"_s, -1, true, at(29, 10, 42));
            QVERIFY(tracker.syncingAccounts().isEmpty());
            QCOMPARE(tracker.account(u"imap_0"_s).progress, -1);
            QCOMPARE(tracker.lastSynced(u"imap_0"_s), at(29, 10, 42).toUTC());
            QCOMPARE(changed.count(), 3);
        }
        // Read back after a restart, before Akonadi reports the account.
        settings->reparseConfiguration();
        AccountSyncTracker restarted(config(u"finished"_s));
        QCOMPARE(restarted.lastSynced(u"imap_0"_s), at(29, 10, 42).toUTC());
        QCOMPARE(restarted.account(u"imap_0"_s).lastSynced, at(29, 10, 42).toUTC());
        restarted.update(u"imap_0"_s, u"Work"_s, Status::Idle, u"Ready"_s, -1, true, at(29, 11, 0));
        QCOMPARE(restarted.lastSyncedDetails(at(29, 12, 0)), u"Work: Last synced 10:42"_s);
    }

    void aSyncWithAnErrorIsNotASuccess()
    {
        AccountSyncTracker tracker(config(u"errors"_s));
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Running, {}, -1, true, at(29, 10, 0));
        tracker.reportError(u"dav_0"_s, u"Calendar"_s, u"Server unreachable"_s);
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Idle, {}, -1, true, at(29, 10, 1));
        QVERIFY(!tracker.lastSynced(u"dav_0"_s).isValid());

        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Running, {}, -1, true, at(29, 10, 5));
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Broken, u"Server unreachable"_s, -1, true, at(29, 10, 6));
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Idle, {}, -1, true, at(29, 10, 7));
        QVERIFY(!tracker.lastSynced(u"dav_0"_s).isValid());
        QVERIFY(tracker.signInAccounts().isEmpty());

        // Going offline in the middle of a sync is not finishing it.
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Running, {}, -1, true, at(29, 10, 10));
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Idle, u"Offline"_s, -1, false, at(29, 10, 11));
        QVERIFY(!tracker.lastSynced(u"dav_0"_s).isValid());

        // An earlier error does not spoil the next sync.
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Running, {}, -1, true, at(29, 10, 20));
        tracker.update(u"dav_0"_s, u"Calendar"_s, Status::Idle, {}, -1, true, at(29, 10, 21));
        QCOMPARE(tracker.lastSynced(u"dav_0"_s), at(29, 10, 21).toUTC());
    }

    void signInShowsUntilTheAccountSyncs()
    {
        AccountSyncTracker tracker(config(u"signin"_s));
        tracker.update(u"imap_0"_s, u"Work"_s, Status::Broken, u"Authentication failed"_s, -1, false, at(29, 9, 0));
        QCOMPARE(tracker.signInAccounts().size(), 1);
        QCOMPARE(tracker.signInAccounts().constFirst().signInMessage, u"Authentication failed"_s);

        // Errors reported on their own count as well.
        tracker.reportError(u"dav_0"_s, u"Calendar"_s, u"Invalid username/password"_s);
        tracker.reportError(u"pop3_0"_s, u"Home"_s, u"Server unreachable"_s);
        QCOMPARE(tracker.signInAccounts().size(), 2);
        QCOMPARE(tracker.signInAccounts().at(0).name, u"Calendar"_s);
        QCOMPARE(tracker.signInAccounts().at(1).name, u"Work"_s);

        // Becoming idle again, as after going offline, is not enough.
        tracker.update(u"imap_0"_s, u"Work"_s, Status::Idle, u"Offline"_s, -1, false, at(29, 9, 5));
        QVERIFY(tracker.account(u"imap_0"_s).signInNeeded);

        tracker.update(u"imap_0"_s, u"Work"_s, Status::Running, {}, -1, true, at(29, 9, 10));
        QVERIFY(tracker.account(u"imap_0"_s).signInNeeded);
        tracker.update(u"imap_0"_s, u"Work"_s, Status::Idle, {}, -1, true, at(29, 9, 11));
        QVERIFY(!tracker.account(u"imap_0"_s).signInNeeded);
        QCOMPARE(tracker.signInAccounts().size(), 1);
    }

    void removingAnAccountForgetsIt()
    {
        const KSharedConfig::Ptr settings = config(u"removed"_s);
        AccountSyncTracker tracker(settings);
        tracker.update(u"imap_0"_s, u"Work"_s, Status::Running, {}, -1, true, at(29, 10, 0));
        tracker.update(u"imap_0"_s, u"Work"_s, Status::Idle, {}, -1, true, at(29, 10, 1));
        QVERIFY(KConfigGroup(settings, QLatin1StringView(AccountSyncTracker::configGroupName)).hasKey(u"imap_0"_s));

        QSignalSpy changed(&tracker, &AccountSyncTracker::changed);
        tracker.remove(u"imap_0"_s);
        QCOMPARE(changed.count(), 1);
        QVERIFY(!tracker.contains(u"imap_0"_s));
        QVERIFY(!tracker.lastSynced(u"imap_0"_s).isValid());
        QVERIFY(!KConfigGroup(settings, QLatin1StringView(AccountSyncTracker::configGroupName)).hasKey(u"imap_0"_s));
    }

    void lastSyncedReadsAsTimeOrDate()
    {
        const QDateTime now = at(29, 12, 0);
        QCOMPARE(AccountSyncTracker::lastSyncedText(at(29, 10, 42).toUTC(), now), u"Last synced 10:42"_s);
        QCOMPARE(AccountSyncTracker::lastSyncedText(at(28, 18, 5), now), u"Last synced yesterday at 18:05"_s);
        QCOMPARE(AccountSyncTracker::lastSyncedText(at(20, 8, 0), now), u"Last synced "_s + QLocale().toString(QDate(2026, 12, 20), QLocale::ShortFormat));
        QVERIFY(AccountSyncTracker::lastSyncedText({}, now).isEmpty());

        QCOMPARE(AccountSyncTracker::syncedWhenText(at(29, 10, 42), now), u"10:42"_s);
        QCOMPARE(AccountSyncTracker::syncedWhenText(at(28, 18, 5), now), u"Yesterday at 18:05"_s);
        QCOMPARE(AccountSyncTracker::syncedWhenText(at(20, 8, 0), now), QLocale().toString(QDate(2026, 12, 20), QLocale::ShortFormat));
        QVERIFY(AccountSyncTracker::syncedWhenText({}, now).isEmpty());
    }

    void progressTextSaysWhatIsKnown()
    {
        AccountSyncTracker::Account account;
        account.message = u"Fetching mail"_s;
        QCOMPARE(AccountSyncTracker::progressText(account), u"Fetching mail"_s);
        account.progress = 10;
        QCOMPARE(AccountSyncTracker::progressText(account), u"10%, Fetching mail"_s);
        account.message.clear();
        QCOMPARE(AccountSyncTracker::progressText(account), u"10%"_s);
    }
};

QTEST_GUILESS_MAIN(AccountSyncTest)

#include "accountsynctest.moc"
