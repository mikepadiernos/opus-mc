/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Event>

#include <QDateTime>

/**
 * New times for events moved or resized in the hour grid (#523).
 */
namespace KMail::EventTiming
{
/** The grid moves and resizes in steps of this many minutes. */
constexpr int stepMinutes = 15;

/**
 * Returns a copy of @p event moved as its occurrence starting at
 * @p occurrenceStart moves to @p start, lasting until @p end. A repeating
 * event's whole series moves by the same amount, keeping its own time zone.
 */
[[nodiscard]] KCalendarCore::Event::Ptr
retimed(const KCalendarCore::Event::Ptr &event, const QDateTime &occurrenceStart, const QDateTime &start, const QDateTime &end);

/** Returns @p hours into @p day, here, to the nearest step and within the day. */
[[nodiscard]] QDateTime timeAt(QDate day, double hours);

/** Returns @p hours to the nearest step, within 0 and 24. */
[[nodiscard]] double snapped(double hours);
}
