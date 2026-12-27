/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/icstransfer.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/Todo>

#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::IcsTransfer;

namespace
{
const QByteArray sample =
    "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nPRODID:-//Test//EN\r\n"
    "BEGIN:VEVENT\r\nUID:standup@example\r\nDTSTAMP:20261201T090000Z\r\nDTSTART:20261222T090000Z\r\nDTEND:20261222T091500Z\r\n"
    "SUMMARY:Standup\r\nRRULE:FREQ=DAILY;COUNT=5\r\nEND:VEVENT\r\n"
    "BEGIN:VEVENT\r\nUID:standup@example\r\nRECURRENCE-ID:20261223T090000Z\r\nDTSTAMP:20261201T090000Z\r\n"
    "DTSTART:20261223T100000Z\r\nDTEND:20261223T101500Z\r\nSUMMARY:Standup, moved\r\nEND:VEVENT\r\n"
    "BEGIN:VEVENT\r\nUID:review@example\r\nDTSTAMP:20261201T090000Z\r\nDTSTART;VALUE=DATE:20261224\r\nSUMMARY:Review\r\nEND:VEVENT\r\n"
    "BEGIN:VTODO\r\nUID:report@example\r\nDTSTAMP:20261201T090000Z\r\nSUMMARY:Report\r\nEND:VTODO\r\n"
    "BEGIN:VJOURNAL\r\nUID:diary@example\r\nDTSTAMP:20261201T090000Z\r\nSUMMARY:Diary\r\nEND:VJOURNAL\r\n"
    "END:VCALENDAR\r\n";

QStringList summaries(const KCalendarCore::Incidence::List &incidences)
{
    QStringList result;
    for (const auto &incidence : incidences) {
        result.append(incidence->summary());
    }
    result.sort();
    return result;
}
}

class IcsTransferTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void readsEventsAndTasks()
    {
        const Reading reading = read(sample);
        QVERIFY(reading.valid);
        QCOMPARE(summaries(reading.incidences), (QStringList{u"Report"_s, u"Review"_s, u"Standup"_s, u"Standup, moved"_s}));
        QCOMPARE(reading.unsupported, 1);
        QVERIFY(!read("not a calendar").valid);
        QVERIFY(!read(QByteArray()).valid);
    }

    void skipsWhatIsThereAlready()
    {
        const Reading reading = read(sample);
        const Plan nothingThere = plan(reading.incidences, {});
        QCOMPARE(nothingThere.toAdd.size(), 4);
        QCOMPARE(nothingThere.alreadyThere, 0);
        // A series that is there takes its changed occurrence with it.
        const Plan again = plan(reading.incidences, {u"standup@example"_s, u"report@example"_s});
        QCOMPARE(summaries(again.toAdd), QStringList{u"Review"_s});
        QCOMPARE(again.alreadyThere, 3);
    }

    void writesAFileThatReadsBack()
    {
        KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
        event->setUid(u"party@example"_s);
        event->setSummary(u"Party, at home"_s);
        event->setDtStart(QDateTime(QDate(2026, 12, 31), QTime(20, 0), QTimeZone::UTC));
        event->setDtEnd(QDateTime(QDate(2026, 12, 31), QTime(23, 0), QTimeZone::UTC));
        const QByteArray data = write({event});
        QVERIFY(data.startsWith("BEGIN:VCALENDAR"));
        const Reading reading = read(data);
        QVERIFY(reading.valid);
        QCOMPARE(reading.incidences.size(), 1);
        QCOMPARE(reading.incidences.constFirst()->uid(), u"party@example"_s);
        QCOMPARE(reading.incidences.constFirst()->summary(), u"Party, at home"_s);
        QCOMPARE(reading.incidences.constFirst()->dtStart(), event->dtStart());
    }
};

QTEST_GUILESS_MAIN(IcsTransferTest)
#include "icstransfertest.moc"
