/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../operations/operationlog.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using KMail::Operation;
using KMail::OperationLog;

class OperationLogTest : public QObject
{
    Q_OBJECT
private:
    const QDateTime mStart = QDateTime(QDate(2026, 12, 22), QTime(9, 0), QTimeZone::UTC);

    QDateTime at(int seconds) const
    {
        return mStart.addSecs(seconds);
    }

private Q_SLOTS:
    void jobsRunAndFinishNewestFirst()
    {
        OperationLog log;
        QAbstractItemModelTester tester(&log, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy counts(&log, &OperationLog::countsChanged);
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, at(0));
        log.started(u"Sender"_s, u"Sending messages"_s, u"dispatcher"_s, Operation::Kind::Send, at(5));
        // A second start of a running job is the same job.
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, at(6));
        QCOMPARE(log.rowCount(), 2);
        QCOMPARE(log.operationAt(0).key, u"Sender"_s);
        QCOMPARE(log.runningCount(), 2);
        QCOMPARE(counts.count(), 2);

        log.progressed(u"imap_0"_s, 40, u"Fetching messages"_s);
        const QModelIndex state = log.index(1, OperationLog::StateColumn);
        QCOMPARE(state.data().toString(), u"Running · 40%: Fetching messages"_s);
        log.progressed(u"imap_0"_s, 250, QString());
        QCOMPARE(log.operationAt(1).percent, 100);
        QCOMPARE(log.operationAt(1).status, u"Fetching messages"_s);

        log.finished(u"imap_0"_s, at(30));
        QCOMPARE(log.operationAt(1).state, Operation::State::Finished);
        QCOMPARE(log.operationAt(1).ended, at(30));
        QCOMPARE(state.data().toString(), u"Done"_s);
        QCOMPARE(log.runningCount(), 1);

        // A later run of the same account is a new row.
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, at(60));
        QCOMPARE(log.rowCount(), 3);
        QCOMPARE(log.index(0, OperationLog::OperationColumn).data(OperationLog::KeyRole).toString(), u"imap_0"_s);
    }

    void accountErrorsFailTheirJob()
    {
        OperationLog log;
        log.started(u"imap_0"_s, u"Work"_s, u"imap_0"_s, Operation::Kind::Sync, at(0));
        log.failed(u"imap_0"_s, u"Work"_s, u"Authentication failed"_s, at(10));
        QCOMPARE(log.rowCount(), 1);
        QCOMPARE(log.operationAt(0).state, Operation::State::Failed);
        QCOMPARE(log.operationAt(0).status, u"Authentication failed"_s);
        QCOMPARE(log.failedCount(), 1);
        // The job finishing afterwards does not hide the failure.
        log.finished(u"imap_0"_s, at(11));
        QCOMPARE(log.operationAt(0).state, Operation::State::Failed);
        // The same error again is not listed twice.
        log.failed(u"imap_0"_s, u"Work"_s, u"Authentication failed"_s, at(20));
        QCOMPARE(log.rowCount(), 1);

        // An error right after a job ended belongs to it.
        log.started(u"pop_0"_s, u"Home"_s, u"pop_0"_s, Operation::Kind::Sync, at(30));
        log.finished(u"pop_0"_s, at(40));
        log.failed(u"pop_0"_s, u"Home"_s, u"Connection refused"_s, at(40 + OperationLog::errorWindowSeconds));
        QCOMPARE(log.rowCount(), 2);
        QCOMPARE(log.operationAt(0).state, Operation::State::Failed);

        // Later, or without a job, it is a failed sync of its own.
        log.failed(u"dav_0"_s, u"Calendar"_s, u"Server not found"_s, at(200));
        QCOMPARE(log.rowCount(), 3);
        QCOMPARE(log.operationAt(0).title, u"Calendar"_s);
        QCOMPARE(log.operationAt(0).kind, Operation::Kind::Sync);
        QCOMPARE(log.failedCount(), 3);

        log.failed(QString(), u"Nobody"_s, u"Ignored"_s, at(300));
        QCOMPARE(log.rowCount(), 3);
    }

    void failuresStayUntilDismissed()
    {
        OperationLog log;
        log.started(u"a"_s, u"A"_s, u"a"_s, Operation::Kind::Sync, at(0));
        log.finished(u"a"_s, at(1));
        log.started(u"b"_s, u"B"_s, u"b"_s, Operation::Kind::Sync, at(2));
        log.canceled(u"b"_s, at(3));
        log.failed(u"c"_s, u"C"_s, u"Broken"_s, at(4));
        log.started(u"d"_s, u"D"_s, u"d"_s, Operation::Kind::Sync, at(5));

        log.clearFinished();
        QCOMPARE(log.rowCount(), 2);
        QCOMPARE(log.operationAt(0).key, u"d"_s);
        QCOMPARE(log.operationAt(1).key, u"c"_s);

        // Only failures can be dismissed.
        log.dismiss(0);
        QCOMPARE(log.rowCount(), 2);
        QSignalSpy counts(&log, &OperationLog::countsChanged);
        log.dismiss(1);
        QCOMPARE(log.rowCount(), 1);
        QCOMPARE(log.failedCount(), 0);
        QCOMPARE(counts.count(), 1);
        log.dismiss(7);
    }

    void oldJobsMakeRoomButFailuresStay()
    {
        OperationLog log;
        log.failed(u"broken"_s, u"Broken"_s, u"Error"_s, at(0));
        for (int i = 0; i < OperationLog::capacity + 10; ++i) {
            const QString key = QString::number(i);
            log.started(key, key, u"imap_0"_s, Operation::Kind::Sync, at(i + 1));
            log.finished(key, at(i + 1));
        }
        QCOMPARE(log.rowCount(), OperationLog::capacity);
        QCOMPARE(log.operationAt(log.rowCount() - 1).key, u"broken"_s);
    }

    void actionsFollowTheJob()
    {
        Operation sync;
        sync.kind = Operation::Kind::Sync;
        sync.account = u"imap_0"_s;
        QCOMPARE(OperationLog::availableActions(sync, true), OperationLog::Actions());
        sync.state = Operation::State::Finished;
        QCOMPARE(OperationLog::availableActions(sync, true), OperationLog::Actions(OperationLog::Action::Retry));
        sync.state = Operation::State::Failed;
        QCOMPARE(OperationLog::availableActions(sync, true),
                 OperationLog::Actions(OperationLog::Action::Retry | OperationLog::Action::SignIn | OperationLog::Action::Dismiss));
        QCOMPARE(OperationLog::availableActions(sync, false), OperationLog::Actions(OperationLog::Action::Retry | OperationLog::Action::Dismiss));

        Operation send;
        send.kind = Operation::Kind::Send;
        send.account = u"dispatcher"_s;
        send.state = Operation::State::Canceled;
        QCOMPARE(OperationLog::availableActions(send, false), OperationLog::Actions(OperationLog::Action::Retry));

        Operation rule;
        rule.kind = Operation::Kind::Rule;
        rule.account = u"akonadi_mailfilter_agent"_s;
        QCOMPARE(OperationLog::availableActions(rule, false), OperationLog::Actions(OperationLog::Action::ReviewRule));

        Operation other;
        other.state = Operation::State::Finished;
        QCOMPARE(OperationLog::availableActions(other, true), OperationLog::Actions());
    }

    void failuresSurviveARestart()
    {
        OperationLog log;
        log.started(u"sync-1"_s, u"Syncing Work"_s, u"akonadi_imap_resource_0"_s, Operation::Kind::Sync, at(0));
        log.failed(u"akonadi_imap_resource_0"_s, u"Work"_s, u"Login failed"_s, at(5));
        log.started(u"send"_s, u"Sending"_s, u"akonadi_maildispatcher_agent"_s, Operation::Kind::Send, at(10));
        log.failed(u"akonadi_maildispatcher_agent"_s, u"Outbox"_s, u"Connection refused"_s, at(12));
        log.started(u"sync-2"_s, u"Syncing Home"_s, u"akonadi_imap_resource_1"_s, Operation::Kind::Sync, at(20));
        log.finished(u"sync-2"_s, at(25));
        log.started(u"sync-3"_s, u"Syncing Feeds"_s, u"akonadi_feed_resource_0"_s, Operation::Kind::Sync, at(30));
        const QByteArray saved = log.saveFailures();

        // Only the failures are kept, in the same order and with their details.
        OperationLog restarted;
        QAbstractItemModelTester tester(&restarted, QAbstractItemModelTester::FailureReportingMode::QtTest);
        restarted.started(u"sync-4"_s, u"Syncing Home"_s, u"akonadi_imap_resource_1"_s, Operation::Kind::Sync, at(100));
        QSignalSpy counts(&restarted, &OperationLog::countsChanged);
        QCOMPARE(restarted.restoreFailures(saved), 2);
        QCOMPARE(counts.count(), 1);
        QCOMPARE(restarted.rowCount(), 3);
        QCOMPARE(restarted.failedCount(), 2);
        QCOMPARE(restarted.runningCount(), 1);
        QCOMPARE(restarted.operationAt(0).key, u"sync-4"_s);
        const Operation &send = restarted.operationAt(1);
        QCOMPARE(send.kind, Operation::Kind::Send);
        QCOMPARE(send.state, Operation::State::Failed);
        QCOMPARE(send.account, u"akonadi_maildispatcher_agent"_s);
        QCOMPARE(send.status, u"Connection refused"_s);
        QCOMPARE(send.started, at(10));
        QCOMPARE(send.ended, at(12));
        const Operation &sync = restarted.operationAt(2);
        QCOMPARE(sync.title, u"Syncing Work"_s);
        QCOMPARE(sync.kind, Operation::Kind::Sync);
        QVERIFY(OperationLog::availableActions(sync, true).testFlag(OperationLog::Action::Retry));
        QVERIFY(OperationLog::availableActions(sync, true).testFlag(OperationLog::Action::SignIn));

        // Dismissed failures are not saved again.
        restarted.dismiss(2);
        OperationLog again;
        QCOMPARE(again.restoreFailures(restarted.saveFailures()), 1);
        QCOMPARE(again.operationAt(0).status, u"Connection refused"_s);
    }

    void unreadableFailuresAreIgnored()
    {
        OperationLog log;
        QSignalSpy counts(&log, &OperationLog::countsChanged);
        QCOMPARE(log.restoreFailures(QByteArray()), 0);
        QCOMPARE(log.restoreFailures("not json"), 0);
        QCOMPARE(log.restoreFailures("{\"failures\": [{}, 3]}"), 0);
        QCOMPARE(log.rowCount(), 0);
        QCOMPARE(counts.count(), 0);
        QCOMPARE(OperationLog().restoreFailures(OperationLog().saveFailures()), 0);
    }
};

QTEST_GUILESS_MAIN(OperationLogTest)

#include "operationlogtest.moc"
