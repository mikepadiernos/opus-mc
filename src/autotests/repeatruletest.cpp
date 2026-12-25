/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../calendar/repeatrule.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/Recurrence>

#include <QBitArray>
#include <QTest>
#include <QTimeZone>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::RepeatRule;

class RepeatRuleTest : public QObject
{
    Q_OBJECT

    // Tuesday 22 December 2026, 09:00.
    const QDateTime mStart = QDateTime(QDate(2026, 12, 22), QTime(9, 0), QTimeZone::systemTimeZone());

    KCalendarCore::Event::Ptr event() const
    {
        KCalendarCore::Event::Ptr result(new KCalendarCore::Event);
        result->setSummary(u"Standup"_s);
        result->setDtStart(mStart);
        result->setDtEnd(mStart.addSecs(900));
        return result;
    }

    static QList<QDate> firstDates(const KCalendarCore::Event::Ptr &event, int count)
    {
        QList<QDate> dates;
        QDateTime at = event->dtStart().addSecs(-1);
        for (int i = 0; i < count; ++i) {
            at = event->recurrence()->getNextDateTime(at);
            if (!at.isValid()) {
                break;
            }
            dates.append(at.date());
        }
        return dates;
    }

private Q_SLOTS:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedKingdom));
    }

    void notRepeatingIsNone()
    {
        QCOMPARE(read(event()), Rule{});
    }

    void weeklyOnChosenDays()
    {
        const auto standup = event();
        Rule rule;
        rule.frequency = Frequency::Weekly;
        rule.interval = 2;
        rule.days = {Qt::Tuesday, Qt::Thursday};
        rule.end = End::AfterCount;
        rule.count = 4;
        apply(standup, rule);
        QVERIFY(standup->recurs());
        QCOMPARE(read(standup), rule);
        QCOMPARE(firstDates(standup, 5), (QList<QDate>{QDate(2026, 12, 22), QDate(2026, 12, 24), QDate(2027, 1, 5), QDate(2027, 1, 7)}));
        QCOMPARE(describe(rule, mStart.date()), u"Every 2 weeks on Tuesday and Thursday, 4 times"_s);
    }

    void dailyUntilADate()
    {
        const auto standup = event();
        Rule rule;
        rule.frequency = Frequency::Daily;
        rule.end = End::OnDate;
        rule.until = QDate(2026, 12, 24);
        apply(standup, rule);
        QCOMPARE(read(standup), rule);
        QCOMPARE(firstDates(standup, 5), (QList<QDate>{QDate(2026, 12, 22), QDate(2026, 12, 23), QDate(2026, 12, 24)}));
        QVERIFY(describe(rule, mStart.date()).startsWith(u"Every day, until "_s));
    }

    void monthlyAndYearlyFollowTheStart()
    {
        const auto standup = event();
        Rule monthly;
        monthly.frequency = Frequency::Monthly;
        apply(standup, monthly);
        QCOMPARE(read(standup), monthly);
        QCOMPARE(firstDates(standup, 3), (QList<QDate>{QDate(2026, 12, 22), QDate(2027, 1, 22), QDate(2027, 2, 22)}));
        QCOMPARE(describe(monthly, mStart.date()), u"Every month on day 22"_s);

        Rule yearly;
        yearly.frequency = Frequency::Yearly;
        apply(standup, yearly);
        QCOMPARE(read(standup), yearly);
        QCOMPARE(firstDates(standup, 2), (QList<QDate>{QDate(2026, 12, 22), QDate(2027, 12, 22)}));
        QCOMPARE(describe(yearly, mStart.date()), u"Every year on 22 December"_s);
    }

    void changingTheRuleKeepsDatesLeftOut()
    {
        const auto standup = event();
        Rule daily;
        daily.frequency = Frequency::Daily;
        apply(standup, daily);
        standup->recurrence()->addExDateTime(mStart.addDays(1));
        Rule weekdays;
        weekdays.frequency = Frequency::Weekly;
        weekdays.days = {Qt::Monday, Qt::Tuesday, Qt::Wednesday, Qt::Thursday, Qt::Friday};
        apply(standup, weekdays);
        QCOMPARE(standup->recurrence()->exDateTimes().size(), 1);
        QVERIFY(!firstDates(standup, 3).contains(QDate(2026, 12, 23)));

        // No longer repeating drops them with the rule.
        apply(standup, Rule{});
        QVERIFY(!standup->recurs());
        QVERIFY(standup->recurrence()->exDateTimes().isEmpty());
    }

    void otherRulesAreLeftAlone()
    {
        const auto secondTuesday = event();
        QBitArray tuesday(7);
        tuesday.setBit(1);
        secondTuesday->recurrence()->setMonthly(1);
        secondTuesday->recurrence()->addMonthlyPos(2, tuesday);
        QVERIFY(!read(secondTuesday));

        const auto extraDate = event();
        Rule daily;
        daily.frequency = Frequency::Daily;
        apply(extraDate, daily);
        extraDate->recurrence()->addRDate(QDate(2027, 3, 1));
        QVERIFY(!read(extraDate));
    }
};

QTEST_GUILESS_MAIN(RepeatRuleTest)
#include "repeatruletest.moc"
