/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "taskquickentry.h"

#include <QRegularExpression>
#include <QStringList>

using namespace Qt::Literals::StringLiterals;

namespace KMail::TaskQuickEntry
{
namespace
{
/** Returns the weekday @p word names, in English or the locale, or 0. */
int weekdayOf(const QString &word, const QLocale &locale)
{
    static const QStringList english{u"monday"_s, u"tuesday"_s, u"wednesday"_s, u"thursday"_s, u"friday"_s, u"saturday"_s, u"sunday"_s};
    const QString lower = word.toLower();
    for (int day = 1; day <= 7; ++day) {
        const QString name = english.at(day - 1);
        if (lower == name || lower == name.left(3) || lower == locale.dayName(day, QLocale::LongFormat).toLower()
            || lower == locale.dayName(day, QLocale::ShortFormat).toLower()) {
            return day;
        }
    }
    return 0;
}

/** The next @p weekday after @p today. */
QDate nextWeekday(QDate today, int weekday)
{
    int days = (weekday - today.dayOfWeek() + 7) % 7;
    return today.addDays(days == 0 ? 7 : days);
}

/** Reads a date from the last one or two @p words, and returns how many it took. */
qsizetype takeDate(const QStringList &words, QDate today, const QLocale &locale, QDate &due)
{
    const qsizetype count = words.size();
    if (count == 0) {
        return 0;
    }
    const QString last = words.constLast().toLower();
    if (count >= 2 && words.at(count - 2).compare(u"next"_s, Qt::CaseInsensitive) == 0) {
        if (last == "week"_L1) {
            due = today.addDays(7);
            return 2;
        }
        if (const int weekday = weekdayOf(last, locale)) {
            due = nextWeekday(today, weekday).addDays(7);
            return 2;
        }
    }
    if (last == "today"_L1) {
        due = today;
        return 1;
    }
    if (last == "tomorrow"_L1) {
        due = today.addDays(1);
        return 1;
    }
    if (const int weekday = weekdayOf(last, locale)) {
        due = nextWeekday(today, weekday);
        return 1;
    }
    // Dates need digits; words such as "Jackal" are never read as one.
    static const QRegularExpression digits(u"\\d"_s);
    if (!words.constLast().contains(digits)) {
        return 0;
    }
    QDate date = QDate::fromString(words.constLast(), Qt::ISODate);
    if (!date.isValid()) {
        date = locale.toDate(words.constLast(), QLocale::ShortFormat);
    }
    if (date.isValid()) {
        due = date;
        return 1;
    }
    return 0;
}
}

Entry parse(const QString &text, QDate today, const QLocale &locale)
{
    Entry entry;
    static const QRegularExpression spaces(u"\\s+"_s);
    QStringList words = text.split(spaces, Qt::SkipEmptyParts);
    static const QRegularExpression priority(u"^!([123])$"_s);
    // A date and a priority, in either order, each at most once.
    for (int round = 0; round < 2 && !words.isEmpty(); ++round) {
        if (entry.priority == 0) {
            if (const QRegularExpressionMatch match = priority.match(words.constLast()); match.hasMatch()) {
                entry.priority = QList<int>{1, 5, 9}.at(match.captured(1).toInt() - 1);
                words.removeLast();
                continue;
            }
        }
        if (!entry.due.isValid()) {
            QDate due;
            if (const qsizetype taken = takeDate(words, today, locale, due); taken > 0) {
                entry.due = due;
                words.remove(words.size() - taken, taken);
                continue;
            }
        }
        break;
    }
    entry.title = words.join(u' ');
    if (entry.title.isEmpty()) {
        // Nothing but a date or priority: it is the title.
        entry = Entry{};
        entry.title = text.simplified();
    }
    return entry;
}

QDate parseDate(const QString &text, QDate today, const QLocale &locale)
{
    static const QRegularExpression spaces(u"\\s+"_s);
    const QStringList words = text.split(spaces, Qt::SkipEmptyParts);
    QDate date;
    return takeDate(words, today, locale, date) == words.size() ? date : QDate();
}
}
