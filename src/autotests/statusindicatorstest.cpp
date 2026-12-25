/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/statusindicators.h"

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
                                 StatusIndicators::operationsName}) {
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
};

QTEST_MAIN(StatusIndicatorsTest)

#include "statusindicatorstest.moc"
