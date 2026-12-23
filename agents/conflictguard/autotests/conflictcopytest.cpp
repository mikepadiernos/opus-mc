/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "conflictcopy.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
using OpusMC::ConflictGuard::conflictCopy;
using OpusMC::ConflictGuard::conflictTitle;

class ConflictCopyTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void eventGetsANewUidAndTitle()
    {
        const QByteArray event =
            "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nBEGIN:VTIMEZONE\r\nTZID:Europe/Paris\r\nEND:VTIMEZONE\r\nBEGIN:VEVENT\r\nUID:abc-1\r\n"
            "SUMMARY:Team lunch\r\nDTSTART;TZID=\"Europe/Paris\":20261223T120000\r\nBEGIN:VALARM\r\nACTION:EMAIL\r\nSUMMARY:Reminder\r\n"
            "END:VALARM\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n";
        const QByteArray expected =
            "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nBEGIN:VTIMEZONE\r\nTZID:Europe/Paris\r\nEND:VTIMEZONE\r\nBEGIN:VEVENT\r\nUID:abc-1-conflict-1\r\n"
            "SUMMARY:Team lunch (conflict copy)\r\nDTSTART;TZID=\"Europe/Paris\":20261223T120000\r\nBEGIN:VALARM\r\nACTION:EMAIL\r\n"
            "SUMMARY:Reminder\r\nEND:VALARM\r\nEND:VEVENT\r\nEND:VCALENDAR\r\n";
        QCOMPARE(conflictCopy(event, u" (conflict copy)"_s, u"-conflict-1"_s), expected);
        QCOMPARE(conflictTitle(event), u"Team lunch"_s);
    }

    void recurrenceExceptionsShareTheNewUid()
    {
        const QByteArray event =
            "BEGIN:VCALENDAR\nBEGIN:VEVENT\nUID:r\nSUMMARY:Standup\nRRULE:FREQ=DAILY\nEND:VEVENT\nBEGIN:VEVENT\nuid:r\n"
            "RECURRENCE-ID:20261224T090000Z\nSUMMARY:Standup moved\nEND:VEVENT\nEND:VCALENDAR\n";
        const QByteArray copy = conflictCopy(event, u" (copy)"_s, u"-c"_s);
        QCOMPARE(copy.count("UID:r-c\n") + copy.count("uid:r-c\n"), 2);
        QVERIFY(copy.contains("SUMMARY:Standup (copy)\n"));
        QVERIFY(copy.contains("SUMMARY:Standup moved (copy)\n"));
        QVERIFY(!copy.contains('\r'));
    }

    void foldedLinesAreUnfolded()
    {
        const QByteArray task = "BEGIN:VCALENDAR\r\nBEGIN:VTODO\r\nUID:long-\r\n uid\r\nSUMMARY:Buy\r\n\t milk\r\nEND:VTODO\r\nEND:VCALENDAR\r\n";
        const QByteArray copy = conflictCopy(task, u" (copy)"_s, u"-c"_s);
        QVERIFY(copy.contains("UID:long-uid-c\r\n"));
        QVERIFY(copy.contains("SUMMARY:Buy milk (copy)\r\n"));
        QCOMPARE(conflictTitle(task), u"Buy milk"_s);
    }

    void contactGetsANewUidAndName()
    {
        const QByteArray contact = "BEGIN:VCARD\r\nVERSION:3.0\r\nUID:c-1\r\nFN:Ada Lovelace\r\nN:Lovelace;Ada;;;\r\nEND:VCARD\r\n";
        const QByteArray copy = conflictCopy(contact, u" (conflict copy)"_s, u"-conflict-1"_s);
        QCOMPARE(copy, QByteArray("BEGIN:VCARD\r\nVERSION:3.0\r\nUID:c-1-conflict-1\r\nFN:Ada Lovelace (conflict copy)\r\nN:Lovelace;Ada;;;\r\nEND:VCARD\r\n"));
        QCOMPARE(conflictTitle(contact), u"Ada Lovelace"_s);
    }

    void titleSuffixIsEscaped()
    {
        const QByteArray contact = "BEGIN:VCARD\nUID:c\nFN:Smith\\, John\nEND:VCARD\n";
        QVERIFY(conflictCopy(contact, u" (copy; 2)"_s, u"-c"_s).contains("FN:Smith\\, John (copy\\; 2)\n"));
        QCOMPARE(conflictTitle(contact), u"Smith, John"_s);
    }

    void otherContentIsNotCopied()
    {
        QVERIFY(conflictCopy("<contactGroup/>", u" (copy)"_s, u"-c"_s).isEmpty());
        QVERIFY(conflictCopy(QByteArray(), u" (copy)"_s, u"-c"_s).isEmpty());
        QVERIFY(conflictTitle("<contactGroup/>").isEmpty());
    }
};

QTEST_GUILESS_MAIN(ConflictCopyTest)

#include "conflictcopytest.moc"
