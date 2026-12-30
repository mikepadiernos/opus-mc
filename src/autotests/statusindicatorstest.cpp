/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/statusindicators.h"

#include <QAction>
#include <QMenu>
#include <QSignalSpy>
#include <QTest>
#include <QToolButton>

using namespace Qt::Literals::StringLiterals;
using KMail::StatusIndicators;

class StatusIndicatorsTest : public QObject
{
    Q_OBJECT

    static QToolButton *button(const StatusIndicators &indicators, const char *name)
    {
        return indicators.findChild<QToolButton *>(QLatin1StringView(name));
    }

    static bool shown(const StatusIndicators &indicators, const char *name)
    {
        return button(indicators, name)->isVisibleTo(&indicators);
    }

private Q_SLOTS:
    void nothingShowsWhileNothingApplies()
    {
        StatusIndicators indicators;
        for (const char *name : {StatusIndicators::connectionName,
                                 StatusIndicators::attentionName,
                                 StatusIndicators::pendingName,
                                 StatusIndicators::outboxName,
                                 StatusIndicators::operationsName,
                                 StatusIndicators::signInName,
                                 StatusIndicators::syncingName,
                                 StatusIndicators::pendingKeysName}) {
            QVERIFY(button(indicators, name));
            QVERIFY2(!shown(indicators, name), name);
        }
    }

    void connectionShowsWhileOffline()
    {
        StatusIndicators indicators;
        QSignalSpy goOnline(&indicators, &StatusIndicators::goOnlineRequested);

        indicators.setConnection(StatusIndicators::Connection::WorkingOffline);
        QVERIFY(shown(indicators, StatusIndicators::connectionName));
        QCOMPARE(button(indicators, StatusIndicators::connectionName)->text(), u"Offline"_s);
        button(indicators, StatusIndicators::connectionName)->click();
        QCOMPARE(goOnline.count(), 1);

        // Without a network, going online is not something the app can do.
        indicators.setConnection(StatusIndicators::Connection::NoNetwork);
        QVERIFY(shown(indicators, StatusIndicators::connectionName));
        QCOMPARE(button(indicators, StatusIndicators::connectionName)->text(), u"No network"_s);
        button(indicators, StatusIndicators::connectionName)->click();
        QCOMPARE(goOnline.count(), 1);

        indicators.setConnection(StatusIndicators::Connection::Online);
        QVERIFY(!shown(indicators, StatusIndicators::connectionName));
    }

    void countsShowWhileAboveZero()
    {
        StatusIndicators indicators;
        QSignalSpy accounts(&indicators, &StatusIndicators::accountsRequested);
        QSignalSpy outbox(&indicators, &StatusIndicators::outboxRequested);

        indicators.setPendingChanges(3);
        QVERIFY(shown(indicators, StatusIndicators::pendingName));
        QCOMPARE(button(indicators, StatusIndicators::pendingName)->text(), u"3 changes to sync"_s);
        button(indicators, StatusIndicators::pendingName)->click();
        QCOMPARE(accounts.count(), 1);
        indicators.setPendingChanges(1);
        QCOMPARE(button(indicators, StatusIndicators::pendingName)->text(), u"1 change to sync"_s);
        indicators.setPendingChanges(0);
        QVERIFY(!shown(indicators, StatusIndicators::pendingName));

        indicators.setOutboxCount(2);
        QVERIFY(shown(indicators, StatusIndicators::outboxName));
        QCOMPARE(button(indicators, StatusIndicators::outboxName)->text(), u"2 messages to send"_s);
        button(indicators, StatusIndicators::outboxName)->click();
        QCOMPARE(outbox.count(), 1);
        indicators.setOutboxCount(0);
        QVERIFY(!shown(indicators, StatusIndicators::outboxName));
    }

    void accountsThatNeedAttention()
    {
        StatusIndicators indicators;
        QSignalSpy accounts(&indicators, &StatusIndicators::accountsRequested);
        indicators.setAttention(2, u"Work: Login failed\nFeeds: not set up"_s);
        QVERIFY(shown(indicators, StatusIndicators::attentionName));
        QCOMPARE(button(indicators, StatusIndicators::attentionName)->text(), u"2 accounts need attention"_s);
        QVERIFY(button(indicators, StatusIndicators::attentionName)->toolTip().startsWith(u"Work: Login failed\n"_s));
        button(indicators, StatusIndicators::attentionName)->click();
        QCOMPARE(accounts.count(), 1);
        indicators.setAttention(1, {});
        QCOMPARE(button(indicators, StatusIndicators::attentionName)->text(), u"1 account needs attention"_s);
        indicators.setAttention(0, {});
        QVERIFY(!shown(indicators, StatusIndicators::attentionName));
    }

    void failuresComeBeforeRunningJobs()
    {
        StatusIndicators indicators;
        QSignalSpy operations(&indicators, &StatusIndicators::operationsRequested);

        indicators.setOperationCounts(2, 0);
        QVERIFY(shown(indicators, StatusIndicators::operationsName));
        QCOMPARE(button(indicators, StatusIndicators::operationsName)->text(), u"2 running"_s);
        indicators.setOperationCounts(2, 1);
        QCOMPARE(button(indicators, StatusIndicators::operationsName)->text(), u"1 failed"_s);
        button(indicators, StatusIndicators::operationsName)->click();
        QCOMPARE(operations.count(), 1);
        indicators.setOperationCounts(0, 0);
        QVERIFY(!shown(indicators, StatusIndicators::operationsName));
    }

    void signInShowsForRefusedAccounts()
    {
        StatusIndicators indicators;
        QSignalSpy signIn(&indicators, &StatusIndicators::signInRequested);
        QToolButton *item = button(indicators, StatusIndicators::signInName);

        indicators.setSignIn({{u"imap_0"_s, u"Work"_s, u"Authentication failed"_s}});
        QVERIFY(shown(indicators, StatusIndicators::signInName));
        QCOMPARE(item->text(), u"Sign In to Work"_s);
        QVERIFY(item->toolTip().contains(u"Authentication failed"_s));
        QVERIFY(!item->menu());
        item->click();
        QCOMPARE(signIn.count(), 1);
        QCOMPARE(signIn.constFirst().constFirst().toString(), u"imap_0"_s);

        // Several are chosen from a menu.
        indicators.setSignIn({{u"imap_0"_s, u"Work"_s, u"Authentication failed"_s}, {u"dav_0"_s, u"Calendar"_s, {}}});
        QCOMPARE(item->text(), u"Sign In (2 accounts)"_s);
        QVERIFY(item->toolTip().contains(u"Work: Authentication failed"_s));
        QVERIFY(item->menu());
        const QList<QAction *> choices = item->menu()->actions();
        QCOMPARE(choices.size(), 2);
        QCOMPARE(choices.at(1)->text(), u"Sign In to Calendar…"_s);
        choices.at(1)->trigger();
        QCOMPARE(signIn.count(), 2);
        QCOMPARE(signIn.constLast().constFirst().toString(), u"dav_0"_s);

        indicators.setSignIn({});
        QVERIFY(!shown(indicators, StatusIndicators::signInName));
    }

    void syncingAccountsShowTheirProgress()
    {
        StatusIndicators indicators;
        QSignalSpy accounts(&indicators, &StatusIndicators::accountsRequested);
        QToolButton *item = button(indicators, StatusIndicators::syncingName);

        indicators.setSyncing({{u"Work"_s, 45, u"45%, Fetching mail"_s}});
        QVERIFY(shown(indicators, StatusIndicators::syncingName));
        QCOMPARE(item->text(), u"Syncing Work (45%)"_s);
        QVERIFY(item->toolTip().contains(u"Work: 45%, Fetching mail"_s));
        item->click();
        QCOMPARE(accounts.count(), 1);

        indicators.setSyncing({{u"Work"_s, -1, {}}, {u"Calendar"_s, 10, u"10%"_s}});
        QCOMPARE(item->text(), u"Syncing 2 accounts"_s);
        QVERIFY(item->toolTip().contains(u"Calendar: 10%"_s));
        indicators.setSyncing({{u"Work"_s, -1, {}}});
        QCOMPARE(item->text(), u"Syncing Work"_s);

        indicators.setSyncing({});
        QVERIFY(!shown(indicators, StatusIndicators::syncingName));
    }

    void lastSyncedShowsOffline()
    {
        StatusIndicators indicators;
        indicators.setLastSynced(u"Work: Last synced 10:42"_s);
        indicators.setConnection(StatusIndicators::Connection::WorkingOffline);
        QVERIFY(button(indicators, StatusIndicators::connectionName)->toolTip().contains(u"Work: Last synced 10:42"_s));
        indicators.setConnection(StatusIndicators::Connection::NoNetwork);
        QVERIFY(button(indicators, StatusIndicators::connectionName)->toolTip().contains(u"Work: Last synced 10:42"_s));
        indicators.setLastSynced(u"Work: Last synced 11:00"_s);
        QVERIFY(button(indicators, StatusIndicators::connectionName)->toolTip().contains(u"Work: Last synced 11:00"_s));
        indicators.setSyncing({{u"Calendar"_s, -1, {}}});
        QVERIFY(button(indicators, StatusIndicators::syncingName)->toolTip().contains(u"Work: Last synced 11:00"_s));
    }

    void pendingKeysShowWhileTyped()
    {
        StatusIndicators indicators;
        QToolButton *item = button(indicators, StatusIndicators::pendingKeysName);
        indicators.setPendingKeys(u"Ctrl+K"_s);
        QVERIFY(shown(indicators, StatusIndicators::pendingKeysName));
        QCOMPARE(item->text(), u"Ctrl+K …"_s);
        QVERIFY(item->accessibleName().contains(u"Ctrl+K"_s));
        QCOMPARE(item->focusPolicy(), Qt::NoFocus);
        indicators.setPendingKeys({});
        QVERIFY(!shown(indicators, StatusIndicators::pendingKeysName));
    }
};

QTEST_MAIN(StatusIndicatorsTest)

#include "statusindicatorstest.moc"
