/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDate>
#include <QLocale>
#include <QString>

/**
 * Reads the Tasks entry line (#351): a title, then optionally a due date such
 * as "tomorrow" or "friday" and a priority such as "!1", in either order.
 */
namespace KMail::TaskQuickEntry
{
struct Entry {
    QString title;
    /** The due date, or an invalid date for none. */
    QDate due;
    /** The iCalendar priority (1 high, 5 medium, 9 low), or 0 for none. */
    int priority = 0;
};

/**
 * Reads @p text typed on @p today. A trailing date or priority is taken out of
 * the title; when nothing else is left, the whole text stays the title.
 */
[[nodiscard]] Entry parse(const QString &text, QDate today, const QLocale &locale = QLocale());

/**
 * Reads @p text typed on @p today as a date and nothing else, such as
 * "tomorrow", "next friday", or a date; returns an invalid date otherwise.
 */
[[nodiscard]] QDate parseDate(const QString &text, QDate today, const QLocale &locale = QLocale());
}
