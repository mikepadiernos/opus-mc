/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/meetinglinks.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace MeetingLinks = KMail::MeetingLinks;

class MeetingLinksTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void recognizesMeetings_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<bool>("meeting");
        QTest::newRow("jitsi") << u"https://meet.jit.si/OpusWeekly"_s << true;
        QTest::newRow("own jitsi") << u"https://jitsi.example.org/standup"_s << true;
        QTest::newRow("talk") << u"https://cloud.example.org/index.php/call/a1b2c3d4"_s << true;
        QTest::newRow("talk short") << u"https://cloud.example.org/call/a1b2c3d4"_s << true;
        QTest::newRow("zoom") << u"https://us02web.zoom.us/j/1234567890?pwd=abc"_s << true;
        QTest::newRow("zoom site") << u"https://zoom.us/pricing"_s << false;
        QTest::newRow("meet") << u"https://meet.google.com/abc-defg-hij"_s << true;
        QTest::newRow("teams") << u"https://teams.microsoft.com/l/meetup-join/19%3ameeting_abc"_s << true;
        QTest::newRow("webex") << u"https://example.webex.com/meet/ada"_s << true;
        QTest::newRow("bbb") << u"https://bbb.example.org/b/ada-x7k-q2p"_s << true;
        QTest::newRow("plain web") << u"https://example.org/agenda"_s << false;
        QTest::newRow("not https") << u"http://meet.jit.si/OpusWeekly"_s << false;
        QTest::newRow("jitsi home") << u"https://meet.jit.si/"_s << false;
    }

    void recognizesMeetings()
    {
        QFETCH(QString, url);
        QFETCH(bool, meeting);
        QCOMPARE(MeetingLinks::isMeeting(QUrl(url)), meeting);
    }

    void findsTheFirstMeetingLink()
    {
        // The place first, then the other fields; ordinary links are passed over.
        QCOMPARE(MeetingLinks::find({u"Room 4"_s, u"See https://example.org/agenda, then join https://meet.jit.si/OpusWeekly."_s}),
                 QUrl(u"https://meet.jit.si/OpusWeekly"_s));
        QCOMPARE(MeetingLinks::find({u"https://meet.google.com/abc-defg-hij"_s, u"https://meet.jit.si/Other"_s}),
                 QUrl(u"https://meet.google.com/abc-defg-hij"_s));
        // In HTML descriptions, as Outlook and Teams write them.
        QCOMPARE(MeetingLinks::find({u"<p><a href=\"https://teams.microsoft.com/l/meetup-join/19%3ameeting_abc?context=x&amp;y=1\">Join</a></p>"_s}),
                 QUrl(u"https://teams.microsoft.com/l/meetup-join/19%3ameeting_abc?context=x&y=1"_s));
        QCOMPARE(MeetingLinks::find({u"(https://cloud.example.org/call/tok3n)"_s}), QUrl(u"https://cloud.example.org/call/tok3n"_s));
        QVERIFY(MeetingLinks::find({u"Room 4"_s, QString(), u"https://example.org"_s}).isEmpty());
    }
};

QTEST_GUILESS_MAIN(MeetingLinksTest)

#include "meetinglinkstest.moc"
