/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../tasks/taskquickentry.h"

#include <QTest>

using namespace Qt::Literals::StringLiterals;
namespace TaskQuickEntry = KMail::TaskQuickEntry;

class TaskQuickEntryTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void parse_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("title");
        QTest::addColumn<QDate>("due");
        QTest::addColumn<int>("priority");

        // Typed on Wednesday, 23 December 2026.
        QTest::newRow("plain") << u"Call Ada"_s << u"Call Ada"_s << QDate() << 0;
        QTest::newRow("today") << u"Call Ada today"_s << u"Call Ada"_s << QDate(2026, 12, 23) << 0;
        QTest::newRow("tomorrow") << u"Call  Ada   Tomorrow"_s << u"Call Ada"_s << QDate(2026, 12, 24) << 0;
        QTest::newRow("weekday") << u"Report friday"_s << u"Report"_s << QDate(2026, 12, 25) << 0;
        QTest::newRow("short weekday") << u"Report Fri"_s << u"Report"_s << QDate(2026, 12, 25) << 0;
        QTest::newRow("same weekday") << u"Report wednesday"_s << u"Report"_s << QDate(2026, 12, 30) << 0;
        QTest::newRow("next weekday") << u"Report next friday"_s << u"Report"_s << QDate(2027, 1, 1) << 0;
        QTest::newRow("next week") << u"Plan next week"_s << u"Plan"_s << QDate(2026, 12, 30) << 0;
        QTest::newRow("iso") << u"Taxes 2027-04-15"_s << u"Taxes"_s << QDate(2027, 4, 15) << 0;
        QTest::newRow("locale") << u"Taxes 15/04/2027"_s << u"Taxes"_s << QDate(2027, 4, 15) << 0;
        QTest::newRow("priority") << u"Send it !1"_s << u"Send it"_s << QDate() << 1;
        QTest::newRow("priority then date") << u"Call Ada !2 today"_s << u"Call Ada"_s << QDate(2026, 12, 23) << 5;
        QTest::newRow("date then priority") << u"Call Ada tomorrow !3"_s << u"Call Ada"_s << QDate(2026, 12, 24) << 9;
        QTest::newRow("not a date") << u"Read The Day of the Jackal"_s << u"Read The Day of the Jackal"_s << QDate() << 0;
        QTest::newRow("numbers") << u"Buy 2"_s << u"Buy 2"_s << QDate() << 0;
        QTest::newRow("not a priority") << u"Shout !4"_s << u"Shout !4"_s << QDate() << 0;
        QTest::newRow("dates in the middle") << u"Friday standup notes"_s << u"Friday standup notes"_s << QDate() << 0;
        QTest::newRow("only a date") << u"Friday"_s << u"Friday"_s << QDate() << 0;
        QTest::newRow("only a priority") << u" !1 "_s << u"!1"_s << QDate() << 0;
    }

    void parse()
    {
        QFETCH(QString, text);
        QFETCH(QString, title);
        QFETCH(QDate, due);
        QFETCH(int, priority);
        const TaskQuickEntry::Entry entry = TaskQuickEntry::parse(text, QDate(2026, 12, 23), QLocale(QLocale::English, QLocale::UnitedKingdom));
        QCOMPARE(entry.title, title);
        QCOMPARE(entry.due, due);
        QCOMPARE(entry.priority, priority);
    }

    void parseDate_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QDate>("date");

        // Typed on Wednesday, 23 December 2026.
        QTest::newRow("today") << u" Today "_s << QDate(2026, 12, 23);
        QTest::newRow("weekday") << u"fri"_s << QDate(2026, 12, 25);
        QTest::newRow("next weekday") << u"next Friday"_s << QDate(2027, 1, 1);
        QTest::newRow("next week") << u"next week"_s << QDate(2026, 12, 30);
        QTest::newRow("iso") << u"2027-04-15"_s << QDate(2027, 4, 15);
        QTest::newRow("locale") << u"15/04/2027"_s << QDate(2027, 4, 15);
        QTest::newRow("empty") << QString() << QDate();
        QTest::newRow("words before") << u"call tomorrow"_s << QDate();
        QTest::newRow("not a date") << u"soon"_s << QDate();
    }

    void parseDate()
    {
        QFETCH(QString, text);
        QFETCH(QDate, date);
        QCOMPARE(TaskQuickEntry::parseDate(text, QDate(2026, 12, 23), QLocale(QLocale::English, QLocale::UnitedKingdom)), date);
    }
};

QTEST_GUILESS_MAIN(TaskQuickEntryTest)

#include "taskquickentrytest.moc"
