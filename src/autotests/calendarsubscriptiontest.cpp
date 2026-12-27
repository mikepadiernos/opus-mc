/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/calendarsubscription.h"
#include "../calendar/subscribedialog.h"

#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::CalendarSubscription;
using KMail::SubscribeDialog;

class CalendarSubscriptionTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void normalizesAddresses_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("url");
        const QString school = u"www.eastrockawayschools.org/sndreq/generateCalendarICS.php?calendar_id=135825"_s;
        QTest::newRow("https") << u"https://"_s + school << u"https://"_s + school;
        QTest::newRow("spaces around") << u"  https://"_s + school + u"\n"_s << u"https://"_s + school;
        QTest::newRow("webcal") << u"webcal://"_s + school << u"https://"_s + school;
        QTest::newRow("WEBCALS") << u"WEBCALS://example.org/a.ics"_s << u"https://example.org/a.ics"_s;
        QTest::newRow("no scheme") << u"example.org/holidays.ics"_s << u"https://example.org/holidays.ics"_s;
        QTest::newRow("http") << u"http://example.org/a.ics"_s << u"http://example.org/a.ics"_s;
        QTest::newRow("empty") << QString() << QString();
        QTest::newRow("words") << u"my calendar"_s << QString();
        QTest::newRow("file") << u"file:///home/me/a.ics"_s << QString();
        QTest::newRow("ftp") << u"ftp://example.org/a.ics"_s << QString();
    }

    void normalizesAddresses()
    {
        QFETCH(QString, text);
        QFETCH(QString, url);
        const QUrl result = CalendarSubscription::normalized(text);
        QCOMPARE(result.isValid() ? result.toString() : QString(), url);
    }

    void suggestsNames()
    {
        QCOMPARE(CalendarSubscription::suggestedName(QUrl(u"https://www.eastrockawayschools.org/sndreq/x.php"_s)), u"eastrockawayschools.org"_s);
        QCOMPARE(CalendarSubscription::suggestedName(QUrl(u"https://calendar.example.org/a.ics"_s)), u"calendar.example.org"_s);
    }

    void dialogFollowsTheAddress()
    {
        SubscribeDialog dialog;
        auto address = dialog.findChild<QLineEdit *>(u"subscribeAddress"_s);
        auto name = dialog.findChild<QLineEdit *>(u"subscribeName"_s);
        auto subscribe = dialog.findChild<QPushButton *>(u"subscribeButton"_s);
        QVERIFY(!subscribe->isEnabled());
        address->setText(u"not an address"_s);
        QVERIFY(!subscribe->isEnabled());
        dialog.setAddress(u"webcal://www.example.org/school.ics"_s);
        QVERIFY(subscribe->isEnabled());
        QCOMPARE(dialog.url(), QUrl(u"https://www.example.org/school.ics"_s));
        QCOMPARE(name->text(), u"example.org"_s);
        // A name typed in is kept as the address changes.
        QTest::keyClicks(name, u" School"_s);
        address->setText(u"https://other.example.org/a.ics"_s);
        QCOMPARE(dialog.name(), u"example.org School"_s);
        QCOMPARE(dialog.minutes(), 60);
        dialog.findChild<QComboBox *>(u"subscribePeriod"_s)->setCurrentIndex(3);
        QCOMPARE(dialog.minutes(), 1440);
    }
};

QTEST_MAIN(CalendarSubscriptionTest)
#include "calendarsubscriptiontest.moc"
