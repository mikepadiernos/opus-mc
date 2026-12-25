/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "eventreminders.h"

#include <KCalendarCore/Alarm>
#include <KLocalizedString>

#include <QLocale>
#include <QTime>

namespace KMail::EventReminders
{
namespace
{
constexpr int minutesPerDay = 24 * 60;

QString durationText(int minutes)
{
    if (minutes % minutesPerDay == 0) {
        return i18ncp("@item reminder", "1 day", "%1 days", minutes / minutesPerDay);
    }
    if (minutes % 60 == 0) {
        return i18ncp("@item reminder", "1 hour", "%1 hours", minutes / 60);
    }
    if (minutes > 60) {
        return i18nc("@item reminder, hours and minutes",
                     "%1 %2",
                     i18ncp("@item reminder", "1 hour", "%1 hours", minutes / 60),
                     i18ncp("@item reminder", "1 minute", "%1 minutes", minutes % 60));
    }
    return i18ncp("@item reminder", "1 minute", "%1 minutes", minutes);
}
}

QList<Choice> choices(bool allDay)
{
    QList<Choice> result{{none, i18nc("@item reminder", "None")}};
    // All-day events start at midnight; their reminders come at 09:00.
    const QList<int> offsets = allDay ? QList<int>{9 * 60, 9 * 60 - minutesPerDay, 9 * 60 - 2 * minutesPerDay, 9 * 60 - 7 * minutesPerDay}
                                      : QList<int>{0, -5, -10, -15, -30, -60, -120, -minutesPerDay, -2 * minutesPerDay, -7 * minutesPerDay};
    for (const int offset : offsets) {
        result.append({offset, describe(offset, allDay)});
    }
    return result;
}

std::optional<int> offsetOf(const KCalendarCore::Incidence::Ptr &incidence)
{
    if (!incidence) {
        return none;
    }
    const KCalendarCore::Alarm::List alarms = incidence->alarms();
    if (alarms.isEmpty()) {
        return none;
    }
    if (alarms.size() > 1) {
        return std::nullopt;
    }
    const KCalendarCore::Alarm::Ptr alarm = alarms.constFirst();
    // Tasks are reminded of from their due date, the end of a to-do.
    const bool task = incidence->type() == KCalendarCore::IncidenceBase::TypeTodo;
    if ((task ? !alarm->hasEndOffset() : !alarm->hasStartOffset()) || alarm->repeatCount() > 0) {
        return std::nullopt;
    }
    const int seconds = (task ? alarm->endOffset() : alarm->startOffset()).asSeconds();
    if (seconds % 60 != 0) {
        return std::nullopt;
    }
    return seconds / 60;
}

void setOffset(const KCalendarCore::Incidence::Ptr &incidence, int offset)
{
    if (!incidence) {
        return;
    }
    incidence->clearAlarms();
    if (offset == none) {
        return;
    }
    KCalendarCore::Alarm::Ptr alarm = incidence->newAlarm();
    alarm->setDisplayAlarm(incidence->summary());
    const KCalendarCore::Duration duration(qint64(offset) * 60);
    if (incidence->type() == KCalendarCore::IncidenceBase::TypeTodo) {
        alarm->setEndOffset(duration);
    } else {
        alarm->setStartOffset(duration);
    }
    alarm->setEnabled(true);
}

QString describe(int offset, bool allDay)
{
    if (offset == none) {
        return i18nc("@item reminder", "None");
    }
    if (allDay) {
        // A day and a time of day: the day before at 09:00 is -15 hours.
        const int days = offset >= 0 ? offset / minutesPerDay : -((-offset + minutesPerDay - 1) / minutesPerDay);
        const int minuteOfDay = offset - days * minutesPerDay;
        const QString time = QLocale().toString(QTime(0, 0).addSecs(minuteOfDay * 60), QLocale::ShortFormat);
        if (days == 0) {
            return i18nc("@item reminder for an all-day event, %1 is a time", "On the day at %1", time);
        }
        if (days == -1) {
            return i18nc("@item reminder for an all-day event, %1 is a time", "The day before at %1", time);
        }
        if (days < 0) {
            return i18ncp("@item reminder for an all-day event, %2 is a time", "1 day before at %2", "%1 days before at %2", -days, time);
        }
        return i18ncp("@item reminder for an all-day event, %2 is a time", "1 day after at %2", "%1 days after at %2", days, time);
    }
    if (offset == 0) {
        return i18nc("@item reminder", "At the start");
    }
    if (offset < 0) {
        return i18nc("@item reminder, %1 is a duration", "%1 before", durationText(-offset));
    }
    return i18nc("@item reminder, %1 is a duration", "%1 after the start", durationText(offset));
}
}
