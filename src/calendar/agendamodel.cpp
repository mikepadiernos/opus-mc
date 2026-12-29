/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "agendamodel.h"

#include <KCalendarCore/Event>
#include <KCalendarCore/OccurrenceIterator>

#include <KLocalizedString>

#include <QFont>
#include <QLocale>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** How far back the agenda looks for events that are still going on today. */
constexpr int earlierDays = 31;

struct Occurrence {
    KCalendarCore::Incidence::Ptr incidence;
    QDateTime start;
    QDateTime end;
    bool allDay = false;
    /** The local day it is listed on: its start, or today when it began earlier. */
    QDate day;
};

/** @p time in the system time zone, which agenda days and times follow. */
QDateTime local(const QDateTime &time)
{
    return time.toTimeZone(QTimeZone::systemTimeZone());
}

QString timeText(const QDateTime &time)
{
    return QLocale().toString(local(time).time(), QLocale::ShortFormat);
}

QString whenText(const Occurrence &occurrence, AgendaModel::Group group)
{
    QString when;
    if (occurrence.allDay) {
        when = i18nc("@item agenda time of an event that lasts all day", "All day");
    } else if (occurrence.end.isValid() && occurrence.end > occurrence.start) {
        when = i18nc("@item agenda start and end time, such as 09:00–10:00", "%1–%2", timeText(occurrence.start), timeText(occurrence.end));
    } else {
        when = timeText(occurrence.start);
    }
    if (group == AgendaModel::Today || group == AgendaModel::Tomorrow) {
        return when;
    }
    // Later days name the date too.
    return i18nc("@item agenda date, then time, such as: Wed 23 Dec, 09:00–10:00", "%1, %2", QLocale().toString(occurrence.day, u"ddd d MMM"_s), when);
}
}

AgendaModel::AgendaModel(const KCalendarCore::Calendar::Ptr &calendar, QObject *parent)
    : QStandardItemModel(parent)
    , mCalendar(calendar)
    , mToday(QDate::currentDate())
{
    mRebuildTimer.setSingleShot(true);
    mRebuildTimer.setInterval(0);
    connect(&mRebuildTimer, &QTimer::timeout, this, &AgendaModel::rebuild);
    mMidnightTimer.setSingleShot(true);
    connect(&mMidnightTimer, &QTimer::timeout, this, [this]() {
        if (!mFixedToday) {
            mToday = QDate::currentDate();
        }
        rebuild();
        scheduleMidnight();
    });
    if (mCalendar) {
        mCalendar->registerObserver(this);
    }
    rebuild();
    scheduleMidnight();
}

AgendaModel::~AgendaModel()
{
    if (mCalendar) {
        mCalendar->unregisterObserver(this);
    }
}

void AgendaModel::setToday(QDate today)
{
    mToday = today;
    mFixedToday = true;
    rebuild();
}

QDate AgendaModel::today() const
{
    return mToday;
}

void AgendaModel::setDays(int days)
{
    mDays = std::max(1, days);
    rebuild();
}

void AgendaModel::setFirstDayOfWeek(Qt::DayOfWeek day)
{
    if (mFirstDayOfWeek == day) {
        return;
    }
    mFirstDayOfWeek = day;
    rebuild();
}

Qt::DayOfWeek AgendaModel::firstDayOfWeek() const
{
    return mFirstDayOfWeek;
}

AgendaModel::Group AgendaModel::groupOf(QDate date, QDate today, Qt::DayOfWeek firstDayOfWeek)
{
    if (date <= today) {
        return Today;
    }
    if (date == today.addDays(1)) {
        return Tomorrow;
    }
    // The week ends the day before its first day.
    const int firstDay = firstDayOfWeek;
    int daysToWeekEnd = (firstDay - today.dayOfWeek() + 7) % 7;
    if (daysToWeekEnd == 0) {
        daysToWeekEnd = 7;
    }
    const QDate weekEnd = today.addDays(daysToWeekEnd - 1);
    return date <= weekEnd ? ThisWeek : Later;
}

QString AgendaModel::groupName(Group group)
{
    switch (group) {
    case Today:
        return i18nc("@title agenda group", "Today");
    case Tomorrow:
        return i18nc("@title agenda group", "Tomorrow");
    case ThisWeek:
        return i18nc("@title agenda group", "This Week");
    case Later:
        return i18nc("@title agenda group", "Later");
    }
    return {};
}

void AgendaModel::setFilter(const std::function<bool(const KCalendarCore::Incidence::Ptr &)> &filter)
{
    mFilter = filter;
    rebuild();
}

bool AgendaModel::isFiltered() const
{
    return bool(mFilter);
}

int AgendaModel::occurrenceCount() const
{
    return mOccurrences;
}

int AgendaModel::occurrenceCount(Group group) const
{
    for (int row = 0; row < rowCount(); ++row) {
        const QStandardItem *groupItem = item(row, WhenColumn);
        if (groupItem->data(GroupRole).toInt() == group) {
            return groupItem->rowCount();
        }
    }
    return 0;
}

void AgendaModel::rebuild()
{
    mRebuildTimer.stop();
    clear();
    setColumnCount(ColumnCount);
    setHorizontalHeaderLabels({i18nc("@title:column agenda", "When"), i18nc("@title:column agenda", "Event")});
    mOccurrences = 0;
    if (!mCalendar) {
        Q_EMIT rebuilt();
        return;
    }

    // Starts earlier so that events which began before today and go on are found too.
    // A named zone rather than local time: some systems turn local time into an
    // odd fixed offset in recurrence calculations, which loses occurrences.
    const QTimeZone zone = QTimeZone::systemTimeZone();
    const QDateTime rangeStart(mToday.addDays(-earlierDays), QTime(0, 0), zone);
    const QDateTime rangeEnd(mToday.addDays(mDays), QTime(0, 0), zone);
    QList<Occurrence> occurrences;
    KCalendarCore::OccurrenceIterator it(*mCalendar, rangeStart, rangeEnd);
    while (it.hasNext()) {
        it.next();
        const KCalendarCore::Incidence::Ptr incidence = it.incidence();
        if (!incidence || incidence->type() != KCalendarCore::IncidenceBase::TypeEvent || (mFilter && !mFilter(incidence))) {
            continue;
        }
        Occurrence occurrence;
        occurrence.incidence = incidence;
        occurrence.start = it.occurrenceStartDate();
        occurrence.end = it.occurrenceEndDate();
        occurrence.allDay = incidence->allDay();
        const QDate startDay = occurrence.allDay ? occurrence.start.date() : local(occurrence.start).date();
        QDate lastDay = startDay;
        if (occurrence.end.isValid()) {
            // All-day ends are inclusive dates; timed ends are exclusive instants.
            lastDay = occurrence.allDay ? occurrence.end.date() : local(occurrence.end).addSecs(-1).date();
        }
        if (lastDay < mToday) {
            continue;
        }
        occurrence.day = std::max(startDay, mToday);
        occurrences.append(occurrence);
    }
    std::sort(occurrences.begin(), occurrences.end(), [](const Occurrence &left, const Occurrence &right) {
        if (left.day != right.day) {
            return left.day < right.day;
        }
        if (left.allDay != right.allDay) {
            return left.allDay;
        }
        if (left.start != right.start) {
            return left.start < right.start;
        }
        return left.incidence->summary().localeAwareCompare(right.incidence->summary()) < 0;
    });

    QStandardItem *groupItem = nullptr;
    int currentGroup = -1;
    for (const Occurrence &occurrence : std::as_const(occurrences)) {
        const Group group = groupOf(occurrence.day, mToday, mFirstDayOfWeek);
        if (group != currentGroup) {
            currentGroup = group;
            groupItem = new QStandardItem(groupName(group));
            groupItem->setData(static_cast<int>(group), GroupRole);
            groupItem->setEditable(false);
            QFont font = groupItem->font();
            font.setBold(true);
            groupItem->setFont(font);
            auto countItem = new QStandardItem;
            countItem->setEditable(false);
            appendRow({groupItem, countItem});
        }
        auto when = new QStandardItem(whenText(occurrence, group));
        auto what = new QStandardItem(occurrence.incidence->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)")
                                                                                : occurrence.incidence->summary());
        for (QStandardItem *item : {when, what}) {
            item->setEditable(false);
            item->setData(occurrence.start, StartRole);
            item->setData(occurrence.end, EndRole);
            item->setData(QVariant::fromValue(occurrence.incidence), IncidenceRole);
            item->setData(occurrence.allDay, AllDayRole);
            if (!occurrence.incidence->location().isEmpty()) {
                item->setToolTip(occurrence.incidence->location());
            }
        }
        groupItem->appendRow({when, what});
        ++mOccurrences;
    }
    // Each group says how many events it has.
    for (int row = 0; row < rowCount(); ++row) {
        QStandardItem *group = item(row, WhenColumn);
        item(row, WhatColumn)->setText(i18ncp("@item agenda group size", "1 event", "%1 events", group->rowCount()));
    }
    Q_EMIT rebuilt();
}

void AgendaModel::scheduleRebuild()
{
    mRebuildTimer.start();
}

void AgendaModel::scheduleMidnight()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime midnight(now.date().addDays(1), QTime(0, 0, 1));
    mMidnightTimer.start(static_cast<int>(std::max<qint64>(1000, now.msecsTo(midnight))));
}

void AgendaModel::calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    scheduleRebuild();
}

void AgendaModel::calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    scheduleRebuild();
}

void AgendaModel::calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar)
{
    Q_UNUSED(incidence)
    Q_UNUSED(calendar)
    scheduleRebuild();
}
} // namespace KMail

#include "moc_agendamodel.cpp"
