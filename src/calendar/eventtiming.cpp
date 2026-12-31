/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "eventtiming.h"

#include <QTimeZone>

#include <algorithm>
#include <cmath>

namespace KMail::EventTiming
{
KCalendarCore::Event::Ptr retimed(const KCalendarCore::Event::Ptr &event, const QDateTime &occurrenceStart, const QDateTime &start, const QDateTime &end)
{
    KCalendarCore::Event::Ptr changed(event->clone());
    const qint64 length = std::max<qint64>(start.msecsTo(end), 0);
    // In the event's own time zone, by days and time of day there, so a series keeps its zone
    // and its time across daylight-saving changes, and only its time moves.
    const QDateTime original = event->dtStart();
    const QTimeZone zone = original.timeRepresentation();
    const QDateTime from = occurrenceStart.toTimeZone(zone);
    const QDateTime to = start.toTimeZone(zone);
    const QDateTime wall =
        QDateTime(original.date(), original.time(), QTimeZone::UTC).addDays(from.date().daysTo(to.date())).addMSecs(from.time().msecsTo(to.time()));
    const QDateTime newStart(wall.date(), wall.time(), zone);
    changed->setDtStart(newStart);
    changed->setDtEnd(newStart.addMSecs(length));
    return changed;
}

double snapped(double hours)
{
    const double steps = 60.0 / stepMinutes;
    return std::clamp(std::round(hours * steps) / steps, 0.0, 24.0);
}

QDateTime timeAt(QDate day, double hours)
{
    const int minutes = static_cast<int>(std::lround(snapped(hours) * 60));
    return QDateTime(day, QTime(0, 0), QTimeZone::systemTimeZone()).addSecs(qint64(minutes) * 60);
}
}
