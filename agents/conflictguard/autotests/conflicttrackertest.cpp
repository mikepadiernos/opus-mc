/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "conflicttracker.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using OpusMC::ConflictGuard::ConflictTracker;

class ConflictTrackerTest : public QObject
{
    Q_OBJECT
private:
    const QDateTime mStart = QDateTime(QDate(2026, 12, 22), QTime(9, 0), QTimeZone::UTC);

    QDateTime at(int seconds) const
    {
        return mStart.addSecs(seconds);
    }

private Q_SLOTS:
    void localChangeAcceptedByTheServer()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "local", u"etag-1"_s, at(0)));
        QVERIFY(tracker.isPending(1));
        QVERIFY(!tracker.changed(1, "local", u"etag-2"_s, at(5)));
        QVERIFY(!tracker.isPending(1));
        // The same version arriving late under the same revision is not a change.
        QVERIFY(!tracker.changed(1, "local", u"etag-2"_s, at(6)));
        QVERIFY(!tracker.isPending(1));
    }

    void serverVersionReplacesALocalChange()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "local", u"etag-1"_s, at(0)));
        QCOMPARE(tracker.changed(1, "server", u"etag-2"_s, at(5)), std::optional<QByteArray>("local"));
        QVERIFY(!tracker.isPending(1));
    }

    void acceptedThenReplacedUnderTheSameRevision()
    {
        // How KDE's DAV resource settles a conflict: it accepts the local change under the
        // server's revision, then stores the server's content under that revision.
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "local", u"etag-1"_s, at(0)));
        QVERIFY(!tracker.changed(1, "local", u"etag-2"_s, at(10)));
        QCOMPARE(tracker.changed(1, "server", u"etag-2"_s, at(11)), std::optional<QByteArray>("local"));
        QVERIFY(!tracker.isPending(1));
        // A late notification bringing the server's version again reports nothing more.
        QVERIFY(!tracker.changed(1, "server", u"etag-2"_s, at(12)));
        QVERIFY(!tracker.isPending(1));
    }

    void lateNotificationsOfAConflictReportItOnce()
    {
        // Both notifications fetched after the replacement bring the server's content.
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "local", u"etag-1"_s, at(0)));
        QCOMPARE(tracker.changed(1, "server", u"etag-2"_s, at(10)), std::optional<QByteArray>("local"));
        QVERIFY(!tracker.changed(1, "server", u"etag-2"_s, at(10)));
        QVERIFY(!tracker.isPending(1));
    }

    void changeAfterTheSettlingTimeIsLocal()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "local", u"etag-1"_s, at(0)));
        QVERIFY(!tracker.changed(1, "local", u"etag-2"_s, at(10)));
        QVERIFY(!tracker.changed(1, "edited again", u"etag-2"_s, at(10 + ConflictTracker::settleSeconds + 1)));
        QVERIFY(tracker.isPending(1));
    }

    void serverOnlyChange()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "server", u"etag-2"_s, at(0)));
        QVERIFY(!tracker.isPending(1));
        // A local change right after it is a local change.
        QVERIFY(!tracker.changed(1, "local", u"etag-2"_s, at(1)));
        QVERIFY(tracker.isPending(1));
    }

    void unknownItemIsFollowedFromItsFirstChange()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.changed(7, "first", u"etag-1"_s, at(0)));
        QVERIFY(!tracker.isPending(7));
        QVERIFY(!tracker.changed(7, "local", u"etag-1"_s, at(1)));
        QVERIFY(tracker.isPending(7));
    }

    void newItemIsAcceptedWhenUploaded()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.changed(3, "created", QString(), at(0)));
        QVERIFY(!tracker.changed(3, "created", u"etag-1"_s, at(1)));
        QVERIFY(!tracker.isPending(3));
    }

    void serializationLinesAreIgnored()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "BEGIN:VEVENT\r\nDTSTAMP:20261222T090000Z\r\nSUMMARY:Lun\r\n ch\r\nEND:VEVENT\r\n", u"etag-1"_s, at(0)));
        QVERIFY(!tracker.changed(1, "BEGIN:VEVENT\nDTSTAMP:20261222T090500Z\nSUMMARY:Lunch\nEND:VEVENT\n", u"etag-2"_s, at(5)));
        QVERIFY(!tracker.isPending(1));
    }

    void removedItemIsForgotten()
    {
        ConflictTracker tracker;
        QVERIFY(!tracker.know(1, u"etag-1"_s));
        QVERIFY(!tracker.changed(1, "local", u"etag-1"_s, at(0)));
        tracker.removed(1);
        QVERIFY(!tracker.isPending(1));
        QVERIFY(tracker.toJson().isEmpty());
    }

    void waitingChangesSurviveARestart()
    {
        ConflictTracker before;
        QVERIFY(!before.know(1, u"etag-1"_s));
        QVERIFY(!before.know(2, u"etag-1"_s));
        QVERIFY(!before.changed(1, "local\r\n\xc3\xa9", u"etag-1"_s, at(0)));
        const QJsonObject saved = before.toJson();
        QCOMPARE(saved.size(), 1);

        ConflictTracker after;
        after.restore(saved);
        QVERIFY(after.isPending(1));
        // Nothing happened while stopped.
        QVERIFY(!after.know(1, u"etag-1"_s));
        QCOMPARE(after.changed(1, "server", u"etag-2"_s, at(60)), std::optional<QByteArray>("local\r\n\xc3\xa9"));
    }

    void waitingChangeSettledWhileStopped()
    {
        ConflictTracker before;
        QVERIFY(!before.know(1, u"etag-1"_s));
        QVERIFY(!before.know(2, u"etag-1"_s));
        QVERIFY(!before.changed(1, "local one", u"etag-1"_s, at(0)));
        QVERIFY(!before.changed(2, "local two", u"etag-1"_s, at(0)));

        ConflictTracker after;
        after.restore(before.toJson());
        // Both were sent while the guard was stopped: one accepted, one replaced.
        QVERIFY(after.know(1, u"etag-2"_s));
        QVERIFY(after.know(2, u"etag-2"_s));
        QVERIFY(!after.changed(1, "local one", u"etag-2"_s, at(60)));
        QCOMPARE(after.changed(2, "server two", u"etag-2"_s, at(60)), std::optional<QByteArray>("local two"));
        QVERIFY(after.toJson().isEmpty());
    }

    void restoreIgnoresDamagedEntries()
    {
        ConflictTracker tracker;
        tracker.restore(QJsonObject{{u"not a number"_s, QJsonObject{{u"content"_s, u"eA=="_s}}}, {u"4"_s, QJsonObject{}}});
        QVERIFY(tracker.toJson().isEmpty());
    }
};

QTEST_GUILESS_MAIN(ConflictTrackerTest)

#include "conflicttrackertest.moc"
