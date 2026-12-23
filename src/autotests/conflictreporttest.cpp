/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../accounts/conflictreport.h"

#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

class ConflictReportTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void readsTheAgentsConflicts()
    {
        const QByteArray json =
            "{\"pending\":{\"12\":{\"remoteRevision\":\"e1\",\"content\":\"eA==\"}},\"conflicts\":["
            "{\"account\":\"akonadi_davgroupware_resource_0\",\"title\":\"Lunch\",\"time\":\"2026-12-22T09:00:00Z\",\"kept\":true},"
            "{\"account\":\"akonadi_davgroupware_resource_1\",\"title\":\"\",\"time\":\"2026-12-22T10:00:00Z\",\"kept\":false},"
            "{\"account\":\"\",\"title\":\"No account\",\"time\":\"2026-12-22T11:00:00Z\"},"
            "{\"account\":\"akonadi_davgroupware_resource_0\",\"title\":\"No time\"},"
            "{\"account\":\"akonadi_davgroupware_resource_0\",\"title\":\"Old file\",\"time\":\"2026-12-22T12:00:00Z\"}]}";
        const QList<ConflictReport::Conflict> conflicts = ConflictReport::parse(json);
        QCOMPARE(conflicts.size(), 3);
        QCOMPARE(conflicts.at(0).account, u"akonadi_davgroupware_resource_0"_s);
        QCOMPARE(conflicts.at(0).title, u"Lunch"_s);
        QCOMPARE(conflicts.at(0).time, QDateTime(QDate(2026, 12, 22), QTime(9, 0), QTimeZone::UTC));
        QVERIFY(conflicts.at(0).kept);
        QVERIFY(!conflicts.at(1).kept);
        QVERIFY(conflicts.at(1).title.isEmpty());
        // A missing "kept" means the copy was stored.
        QVERIFY(conflicts.at(2).kept);
    }

    void damagedOrMissingFilesHaveNoConflicts()
    {
        QVERIFY(ConflictReport::parse("not json").isEmpty());
        QVERIFY(ConflictReport::parse("{\"conflicts\":{}}").isEmpty());
        QTemporaryDir dir;
        QVERIFY(ConflictReport::read(dir.filePath(u"missing.json"_s)).isEmpty());
        QVERIFY(ConflictReport::path().endsWith(u"/opus-mc/conflictguard/akonadi_opusmc_conflictguard_agent.json"_s));
    }

    void unseenConflictsOfAnAccount()
    {
        const QDateTime nine(QDate(2026, 12, 22), QTime(9, 0), QTimeZone::UTC);
        const QList<ConflictReport::Conflict> conflicts = {
            {u"a"_s, u"First"_s, nine, true},
            {u"b"_s, u"Other account"_s, nine.addSecs(60), true},
            {u"a"_s, u"Second"_s, nine.addSecs(120), true},
        };
        QCOMPARE(ConflictReport::unseen(conflicts, u"a"_s, {}).size(), 2);
        const QList<ConflictReport::Conflict> after = ConflictReport::unseen(conflicts, u"a"_s, nine);
        QCOMPARE(after.size(), 1);
        QCOMPARE(after.constFirst().title, u"Second"_s);
        QVERIFY(ConflictReport::unseen(conflicts, u"a"_s, nine.addSecs(120)).isEmpty());
        QVERIFY(ConflictReport::unseen(conflicts, u"c"_s, {}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ConflictReportTest)

#include "conflictreporttest.moc"
