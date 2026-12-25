/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "repeatrule.h"

#include <KCalendarCore/Recurrence>
#include <KLocalizedString>

#include <QBitArray>
#include <QLocale>

#include <algorithm>

namespace KMail::RepeatRule
{
namespace
{
QList<Qt::DayOfWeek> daysOf(const QBitArray &bits)
{
    QList<Qt::DayOfWeek> days;
    for (int day = 0; day < 7 && day < bits.size(); ++day) {
        if (bits.testBit(day)) {
            days.append(static_cast<Qt::DayOfWeek>(day + 1));
        }
    }
    return days;
}

QString dayList(const QList<Qt::DayOfWeek> &days)
{
    QStringList names;
    for (const Qt::DayOfWeek day : days) {
        names.append(QLocale().dayName(day));
    }
    return QLocale().createSeparatedList(names);
}
}

std::optional<Rule> read(const KCalendarCore::Incidence::Ptr &incidence)
{
    if (!incidence || !incidence->recurs()) {
        return Rule{};
    }
    const KCalendarCore::Recurrence *recurrence = incidence->recurrence();
    // Extra dates, or rules that leave dates out, are beyond the dialog.
    if (!recurrence->rDates().isEmpty() || !recurrence->rDateTimes().isEmpty() || !recurrence->exRules().isEmpty()) {
        return std::nullopt;
    }
    const QDate start = incidence->dtStart().date();
    Rule rule;
    rule.interval = std::max(1, recurrence->frequency());
    switch (recurrence->recurrenceType()) {
    case KCalendarCore::Recurrence::rDaily:
        rule.frequency = Frequency::Daily;
        break;
    case KCalendarCore::Recurrence::rWeekly:
        rule.frequency = Frequency::Weekly;
        rule.days = daysOf(recurrence->days());
        break;
    case KCalendarCore::Recurrence::rMonthlyDay: {
        const QList<int> days = recurrence->monthDays();
        if (!days.isEmpty() && days != QList<int>{start.day()}) {
            return std::nullopt;
        }
        rule.frequency = Frequency::Monthly;
        break;
    }
    case KCalendarCore::Recurrence::rYearlyMonth: {
        const QList<int> days = recurrence->yearDates();
        const QList<int> months = recurrence->yearMonths();
        if ((!days.isEmpty() && days != QList<int>{start.day()}) || (!months.isEmpty() && months != QList<int>{start.month()})) {
            return std::nullopt;
        }
        rule.frequency = Frequency::Yearly;
        break;
    }
    default:
        return std::nullopt;
    }
    const int duration = recurrence->duration();
    if (duration > 0) {
        rule.end = End::AfterCount;
        rule.count = duration;
    } else if (duration == 0) {
        rule.end = End::OnDate;
        rule.until = recurrence->endDate();
    }
    return rule;
}

void apply(const KCalendarCore::Incidence::Ptr &incidence, const Rule &rule, Qt::DayOfWeek weekStart)
{
    if (!incidence) {
        return;
    }
    KCalendarCore::Recurrence *recurrence = incidence->recurrence();
    if (rule.frequency == Frequency::None) {
        recurrence->clear();
        return;
    }
    // The rule changes; the dates left out of the series stay.
    recurrence->unsetRecurs();
    const QDate start = incidence->dtStart().date();
    const int interval = std::max(1, rule.interval);
    switch (rule.frequency) {
    case Frequency::None:
        break;
    case Frequency::Daily:
        recurrence->setDaily(interval);
        break;
    case Frequency::Weekly: {
        QBitArray days(7);
        const QList<Qt::DayOfWeek> chosen = rule.days.isEmpty() ? QList<Qt::DayOfWeek>{static_cast<Qt::DayOfWeek>(start.dayOfWeek())} : rule.days;
        for (const Qt::DayOfWeek day : chosen) {
            days.setBit(day - 1);
        }
        recurrence->setWeekly(interval, days, weekStart);
        break;
    }
    case Frequency::Monthly:
        recurrence->setMonthly(interval);
        recurrence->addMonthlyDate(static_cast<short>(start.day()));
        break;
    case Frequency::Yearly:
        recurrence->setYearly(interval);
        recurrence->addYearlyDate(start.day());
        recurrence->addYearlyMonth(static_cast<short>(start.month()));
        break;
    }
    switch (rule.end) {
    case End::Never:
        recurrence->setDuration(-1);
        break;
    case End::OnDate:
        recurrence->setEndDate(rule.until.isValid() ? rule.until : start);
        break;
    case End::AfterCount:
        recurrence->setDuration(std::max(1, rule.count));
        break;
    }
}

QString describe(const Rule &rule, QDate start)
{
    QString text;
    const int n = std::max(1, rule.interval);
    switch (rule.frequency) {
    case Frequency::None:
        return i18nc("@item repeat rule", "Does not repeat");
    case Frequency::Daily:
        text = i18ncp("@item repeat rule", "Every day", "Every %1 days", n);
        break;
    case Frequency::Weekly: {
        const QList<Qt::DayOfWeek> days = rule.days.isEmpty() ? QList<Qt::DayOfWeek>{static_cast<Qt::DayOfWeek>(start.dayOfWeek())} : rule.days;
        text = i18ncp("@item repeat rule, %2 lists days", "Every week on %2", "Every %1 weeks on %2", n, dayList(days));
        break;
    }
    case Frequency::Monthly:
        text = i18ncp("@item repeat rule, %2 is a day of the month", "Every month on day %2", "Every %1 months on day %2", n, start.day());
        break;
    case Frequency::Yearly:
        text = i18ncp("@item repeat rule, %2 is a day and month", "Every year on %2", "Every %1 years on %2", n, QLocale().toString(start, u"d MMMM"));
        break;
    }
    switch (rule.end) {
    case End::Never:
        return text;
    case End::OnDate:
        return i18nc("@item repeat rule, then its last day", "%1, until %2", text, QLocale().toString(rule.until, QLocale::ShortFormat));
    case End::AfterCount:
        return i18ncp("@item repeat rule, then how many times", "%2, once", "%2, %1 times", rule.count, text);
    }
    return text;
}
}
