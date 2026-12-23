/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "monthmodel.h"

#include <KCalendarCore/OccurrenceIterator>

#include <KLocalizedString>

#include <QLocale>
#include <QTimeZone>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QDateTime inSystemZone(const QDateTime &time)
{
    return time.toTimeZone(QTimeZone::systemTimeZone());
}
}

MonthModel::MonthModel(const KCalendarCore::Calendar::Ptr &calendar, QObject *parent)
    : QAbstractTableModel(parent)
    , mCalendar(calendar)
    , mToday(QDate::currentDate())
{
    mRebuildTimer.setSingleShot(true);
    mRebuildTimer.setInterval(0);
    connect(&mRebuildTimer, &QTimer::timeout, this, &MonthModel::rebuild);
    if (mCalendar) {
        mCalendar->registerObserver(this);
    }
    setMonth(mToday);
}

MonthModel::~MonthModel()
{
    if (mCalendar) {
        mCalendar->unregisterObserver(this);
    }
}

QDate MonthModel::gridStart(QDate day, Qt::DayOfWeek firstDayOfWeek)
{
    const QDate first(day.year(), day.month(), 1);
    const int back = (first.dayOfWeek() - firstDayOfWeek + 7) % 7;
    return first.addDays(-back);
}

QDate MonthModel::weekStart(QDate day, Qt::DayOfWeek firstDayOfWeek)
{
    return day.addDays(-((day.dayOfWeek() - firstDayOfWeek + 7) % 7));
}

void MonthModel::setMonth(QDate day)
{
    mDay = day;
    mMonth = QDate(day.year(), day.month(), 1);
    rebuild();
}

QDate MonthModel::month() const
{
    return mMonth;
}

void MonthModel::setSpan(Span span)
{
    if (mSpan == span) {
        return;
    }
    mSpan = span;
    rebuild();
}

MonthModel::Span MonthModel::span() const
{
    return mSpan;
}

bool MonthModel::showsWeeks() const
{
    return mSpan == Span::Month || mSpan == Span::Weeks;
}

QDate MonthModel::firstDay() const
{
    return mDates.isEmpty() ? QDate() : mDates.constFirst();
}

QDate MonthModel::lastDay() const
{
    return mDates.isEmpty() ? QDate() : mDates.constLast();
}

void MonthModel::setFirstDayOfWeek(Qt::DayOfWeek day)
{
    if (mFirstDayOfWeek == day) {
        return;
    }
    mFirstDayOfWeek = day;
    rebuild();
}

Qt::DayOfWeek MonthModel::firstDayOfWeek() const
{
    return mFirstDayOfWeek;
}

void MonthModel::setWorkDays(const QList<Qt::DayOfWeek> &days)
{
    if (days.isEmpty() || days == mWorkDays) {
        return;
    }
    mWorkDays = days;
    rebuild();
}

QList<Qt::DayOfWeek> MonthModel::workDays() const
{
    return mWorkDays;
}

void MonthModel::setCustomDays(int days)
{
    days = std::clamp(days, minimumDays, maximumDays);
    if (mCustomDays == days) {
        return;
    }
    mCustomDays = days;
    rebuild();
}

int MonthModel::customDays() const
{
    return mCustomDays;
}

void MonthModel::setCustomWeeks(int weeks)
{
    weeks = std::clamp(weeks, minimumWeeks, maximumWeeks);
    if (mCustomWeeks == weeks) {
        return;
    }
    mCustomWeeks = weeks;
    rebuild();
}

int MonthModel::customWeeks() const
{
    return mCustomWeeks;
}

void MonthModel::setToday(QDate today)
{
    mToday = today;
    rebuild();
}

void MonthModel::rebuild()
{
    mRebuildTimer.stop();
    beginResetModel();
    mDates.clear();
    switch (mSpan) {
    case Span::Month:
        mStart = gridStart(mMonth, mFirstDayOfWeek);
        mColumns = 7;
        for (int i = 0; i < weeks * 7; ++i) {
            mDates.append(mStart.addDays(i));
        }
        break;
    case Span::Weeks:
        mStart = weekStart(mDay, mFirstDayOfWeek);
        mColumns = 7;
        for (int i = 0; i < mCustomWeeks * 7; ++i) {
            mDates.append(mStart.addDays(i));
        }
        break;
    case Span::Week:
    case Span::WorkWeek:
        mStart = weekStart(mDay, mFirstDayOfWeek);
        for (int i = 0; i < 7; ++i) {
            const QDate date = mStart.addDays(i);
            if (mSpan == Span::Week || mWorkDays.contains(static_cast<Qt::DayOfWeek>(date.dayOfWeek()))) {
                mDates.append(date);
            }
        }
        mColumns = static_cast<int>(mDates.size());
        break;
    case Span::Days:
        mStart = mDay;
        mColumns = mCustomDays;
        for (int i = 0; i < mCustomDays; ++i) {
            mDates.append(mStart.addDays(i));
        }
        break;
    }
    mEntries.clear();
    if (mCalendar) {
        const QDate last = lastDay();
        const QTimeZone zone = QTimeZone::systemTimeZone();
        // Starts a month earlier so that long events which began before the grid are found too.
        KCalendarCore::OccurrenceIterator it(*mCalendar, QDateTime(mStart.addDays(-31), QTime(0, 0), zone), QDateTime(last.addDays(1), QTime(0, 0), zone));
        while (it.hasNext()) {
            it.next();
            const KCalendarCore::Incidence::Ptr incidence = it.incidence();
            if (!incidence || incidence->type() != KCalendarCore::IncidenceBase::TypeEvent) {
                continue;
            }
            Entry entry;
            entry.occurrence.incidence = incidence;
            entry.occurrence.start = it.occurrenceStartDate();
            entry.occurrence.end = it.occurrenceEndDate();
            entry.occurrence.allDay = incidence->allDay();
            entry.allDay = incidence->allDay();
            const QDateTime &start = entry.occurrence.start;
            const QDateTime &end = entry.occurrence.end;
            const QDate firstDay = entry.allDay ? start.date() : inSystemZone(start).date();
            QDate lastDay = firstDay;
            if (end.isValid() && end > start) {
                lastDay = entry.allDay ? end.date() : inSystemZone(end).addSecs(-1).date();
            }
            const QString title = incidence->summary().isEmpty() ? i18nc("@item an event without a title", "(No title)") : incidence->summary();
            for (QDate date = std::max(firstDay, mStart); date <= std::min(lastDay, last); date = date.addDays(1)) {
                Entry onDay = entry;
                // A timed event shows its time on its first day; other days it runs all day.
                const bool startsToday = date == firstDay && !entry.allDay;
                onDay.allDay = !startsToday;
                onDay.line = startsToday
                    ? i18nc("@item month view event, time then title", "%1 %2", QLocale().toString(inSystemZone(start).time(), QLocale::ShortFormat), title)
                    : title;
                mEntries[date].append(onDay);
            }
        }
        for (auto it = mEntries.begin(); it != mEntries.end(); ++it) {
            std::sort(it->begin(), it->end(), [](const Entry &left, const Entry &right) {
                if (left.allDay != right.allDay) {
                    return left.allDay;
                }
                if (left.occurrence.start != right.occurrence.start) {
                    return left.occurrence.start < right.occurrence.start;
                }
                return left.line.localeAwareCompare(right.line) < 0;
            });
        }
    }
    endResetModel();
}

QDate MonthModel::dateAt(const QModelIndex &index) const
{
    return mDates.value(index.row() * mColumns + index.column());
}

QModelIndex MonthModel::indexOf(QDate date) const
{
    const qsizetype offset = mDates.indexOf(date);
    if (offset < 0 || mColumns <= 0) {
        return {};
    }
    return index(int(offset / mColumns), int(offset % mColumns));
}

KCalendarCore::Incidence::List MonthModel::eventsOn(QDate date) const
{
    KCalendarCore::Incidence::List events;
    const QList<Entry> entries = mEntries.value(date);
    for (const Entry &entry : entries) {
        events.append(entry.occurrence.incidence);
    }
    return events;
}

QList<MonthModel::Occurrence> MonthModel::occurrencesOn(QDate date) const
{
    QList<Occurrence> occurrences;
    const QList<Entry> entries = mEntries.value(date);
    for (const Entry &entry : entries) {
        occurrences.append(entry.occurrence);
    }
    return occurrences;
}

int MonthModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() || mColumns <= 0 ? 0 : int(mDates.size() / mColumns);
}

int MonthModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : mColumns;
}

QVariant MonthModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const QDate date = dateAt(index);
    switch (role) {
    case Qt::DisplayRole:
        return QString::number(date.day());
    case Qt::AccessibleTextRole:
    case Qt::ToolTipRole: {
        QStringList lines{QLocale().toString(date, QLocale::LongFormat)};
        const QList<Entry> entries = mEntries.value(date);
        for (const Entry &entry : entries) {
            lines.append(entry.line);
        }
        return lines.join(u'\n');
    }
    case DateRole:
        return date;
    case InMonthRole:
        // Only the month grid has days of other months to dim.
        return mSpan != Span::Month || (date.month() == mMonth.month() && date.year() == mMonth.year());
    case IsTodayRole:
        return date == mToday;
    case EventLinesRole: {
        QStringList lines;
        const QList<Entry> entries = mEntries.value(date);
        for (const Entry &entry : entries) {
            lines.append(entry.line);
        }
        return lines;
    }
    default:
        return {};
    }
}

QVariant MonthModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole || section < 0 || section >= mColumns || mDates.isEmpty()) {
        return {};
    }
    const QDate date = mDates.at(section);
    if (showsWeeks()) {
        return QLocale().dayName(date.dayOfWeek(), QLocale::ShortFormat);
    }
    // A row of days names each with its date, as it may not be a whole week.
    return i18nc("@title:column weekday and day of the month", "%1 %2", QLocale().dayName(date.dayOfWeek(), QLocale::ShortFormat), date.day());
}

void MonthModel::calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRebuildTimer.start();
}

void MonthModel::calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRebuildTimer.start();
}

void MonthModel::calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar)
{
    Q_UNUSED(incidence)
    Q_UNUSED(calendar)
    mRebuildTimer.start();
}
} // namespace KMail

#include "moc_monthmodel.cpp"
