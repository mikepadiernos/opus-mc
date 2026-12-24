/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KConfigGroup>
#include <KSharedConfig>

#include <QLocale>

/**
 * The first day of the week chosen in the Calendar workspace (#372), for
 * every view and date picker that shows weeks.
 */
namespace KMail::FirstDayOfWeek
{
/** Returns the day for the setting @p setting: 1 for Monday through 7 for Sunday, or 0 for the locale's. */
[[nodiscard]] inline Qt::DayOfWeek fromSetting(int setting)
{
    return setting >= Qt::Monday && setting <= Qt::Sunday ? static_cast<Qt::DayOfWeek>(setting) : QLocale().firstDayOfWeek();
}

/** Returns the day currently chosen, as kept in `[CalendarWorkspace] FirstDayOfWeek`. */
[[nodiscard]] inline Qt::DayOfWeek chosen()
{
    return fromSetting(KSharedConfig::openConfig()->group(QStringLiteral("CalendarWorkspace")).readEntry("FirstDayOfWeek", 0));
}
}
