/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "icstransfer.h"

#include <KCalendarCore/ICalFormat>
#include <KCalendarCore/MemoryCalendar>

#include <QTimeZone>

namespace KMail::IcsTransfer
{
Reading read(const QByteArray &data)
{
    Reading reading;
    auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
    KCalendarCore::ICalFormat format;
    if (data.trimmed().isEmpty() || !format.fromRawString(calendar, data)) {
        return reading;
    }
    reading.valid = true;
    const KCalendarCore::Event::List events = calendar->rawEvents();
    for (const KCalendarCore::Event::Ptr &event : events) {
        reading.incidences.append(event);
    }
    const KCalendarCore::Todo::List todos = calendar->rawTodos();
    for (const KCalendarCore::Todo::Ptr &todo : todos) {
        reading.incidences.append(todo);
    }
    reading.unsupported = static_cast<int>(calendar->rawJournals().size());
    return reading;
}

Plan plan(const KCalendarCore::Incidence::List &incoming, const QSet<QString> &existingUids)
{
    Plan result;
    for (const KCalendarCore::Incidence::Ptr &incidence : incoming) {
        // A changed occurrence goes with its series: both are there, or both are new.
        if (existingUids.contains(incidence->uid())) {
            ++result.alreadyThere;
        } else {
            result.toAdd.append(incidence);
        }
    }
    return result;
}

QByteArray write(const KCalendarCore::Incidence::List &incidences)
{
    auto calendar = KCalendarCore::MemoryCalendar::Ptr(new KCalendarCore::MemoryCalendar(QTimeZone::systemTimeZone()));
    for (const KCalendarCore::Incidence::Ptr &incidence : incidences) {
        calendar->addIncidence(KCalendarCore::Incidence::Ptr(incidence->clone()));
    }
    KCalendarCore::ICalFormat format;
    return format.toString(calendar).toUtf8();
}
}
