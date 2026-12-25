/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Incidence>

#include <QDate>
#include <QList>
#include <QString>

#include <optional>

/**
 * An event's repeat rule as the event dialog edits it (#454): daily, weekly
 * on chosen days, monthly on the start's day, or yearly on the start's date,
 * every so many of them, ending never, on a date, or after a number of times.
 * Rules beyond that, such as "the second Tuesday", are read as nothing, so
 * the dialog leaves them as they are.
 */
namespace KMail::RepeatRule
{
enum class Frequency {
    None,
    Daily,
    Weekly,
    Monthly,
    Yearly,
};

enum class End {
    Never,
    OnDate,
    AfterCount,
};

struct Rule {
    Frequency frequency = Frequency::None;
    /** Every so many days, weeks, months, or years. */
    int interval = 1;
    /** The days of a weekly rule; empty means the start's day. */
    QList<Qt::DayOfWeek> days;
    End end = End::Never;
    /** The last day it may happen on, for End::OnDate. */
    QDate until;
    /** How many times it happens, for End::AfterCount. */
    int count = 0;

    bool operator==(const Rule &) const = default;
};

/** Returns the rule of @p incidence, a None rule when it does not repeat, or nothing when the rule is one the dialog cannot show. */
[[nodiscard]] std::optional<Rule> read(const KCalendarCore::Incidence::Ptr &incidence);

/**
 * Gives @p incidence @p rule, counting from its start, with weeks starting on
 * @p weekStart. Dates left out of the series are kept while it still repeats.
 */
void apply(const KCalendarCore::Incidence::Ptr &incidence, const Rule &rule, Qt::DayOfWeek weekStart = Qt::Monday);

/** Describes @p rule for an event starting on @p start, such as "Every 2 weeks on Monday and Wednesday, 10 times". */
[[nodiscard]] QString describe(const Rule &rule, QDate start);
}
