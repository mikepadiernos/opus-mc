/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "yearview.h"

#include <KCalendarCore/OccurrenceIterator>
#include <KLocalizedString>

#include <QCalendarWidget>
#include <QGridLayout>
#include <QLabel>
#include <QLocale>
#include <QTextCharFormat>
#include <QTimeZone>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
YearView::YearView(const KCalendarCore::Calendar::Ptr &calendar, QWidget *parent)
    : QWidget(parent)
    , mCalendar(calendar)
    , mYear(QDate::currentDate().year())
    , mToday(QDate::currentDate())
{
    setObjectName(u"yearView"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Year"));
    auto grid = new QGridLayout(this);
    grid->setContentsMargins({});
    for (int month = 1; month <= 12; ++month) {
        auto box = new QWidget(this);
        auto boxLayout = new QVBoxLayout(box);
        boxLayout->setContentsMargins({});
        auto label = new QLabel(QLocale().standaloneMonthName(month), box);
        QFont font = label->font();
        font.setBold(true);
        label->setFont(font);
        auto calendarWidget = new QCalendarWidget(box);
        calendarWidget->setObjectName(u"yearMonth%1"_s.arg(month));
        calendarWidget->setNavigationBarVisible(false);
        calendarWidget->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        calendarWidget->setHorizontalHeaderFormat(QCalendarWidget::SingleLetterDayNames);
        calendarWidget->setGridVisible(false);
        calendarWidget->setAccessibleName(label->text());
        label->setBuddy(calendarWidget);
        boxLayout->addWidget(label);
        boxLayout->addWidget(calendarWidget, 1);
        grid->addWidget(box, (month - 1) / 4, (month - 1) % 4);
        connect(calendarWidget, &QCalendarWidget::clicked, this, &YearView::dateChosen);
        connect(calendarWidget, &QCalendarWidget::activated, this, &YearView::dateChosen);
        mMonths.append(calendarWidget);
        mMonthLabels.append(label);
    }
    mRefreshTimer.setSingleShot(true);
    mRefreshTimer.setInterval(0);
    connect(&mRefreshTimer, &QTimer::timeout, this, &YearView::refresh);
    if (mCalendar) {
        mCalendar->registerObserver(this);
    }
    setFirstDayOfWeek(QLocale().firstDayOfWeek());
    refresh();
}

YearView::~YearView()
{
    if (mCalendar) {
        mCalendar->unregisterObserver(this);
    }
}

QHash<QDate, int> YearView::eventCounts(const KCalendarCore::Calendar::Ptr &calendar, int year)
{
    QHash<QDate, int> counts;
    if (!calendar) {
        return counts;
    }
    const QDate first(year, 1, 1);
    const QDate last(year, 12, 31);
    const QTimeZone zone = QTimeZone::systemTimeZone();
    // Starts a month earlier so that events which began in December are found too.
    KCalendarCore::OccurrenceIterator it(*calendar, QDateTime(first.addDays(-31), QTime(0, 0), zone), QDateTime(last.addDays(1), QTime(0, 0), zone));
    while (it.hasNext()) {
        it.next();
        const KCalendarCore::Incidence::Ptr incidence = it.incidence();
        if (!incidence || incidence->type() != KCalendarCore::IncidenceBase::TypeEvent) {
            continue;
        }
        const bool allDay = incidence->allDay();
        const QDateTime start = it.occurrenceStartDate();
        const QDateTime end = it.occurrenceEndDate();
        const QDate firstDay = allDay ? start.date() : start.toTimeZone(zone).date();
        QDate lastDay = firstDay;
        if (end.isValid() && end > start) {
            lastDay = allDay ? end.date() : end.toTimeZone(zone).addSecs(-1).date();
        }
        for (QDate date = std::max(firstDay, first); date <= std::min(lastDay, last); date = date.addDays(1)) {
            ++counts[date];
        }
    }
    return counts;
}

void YearView::setYear(int year)
{
    if (mYear == year) {
        return;
    }
    mYear = year;
    refresh();
}

int YearView::year() const
{
    return mYear;
}

void YearView::setFirstDayOfWeek(Qt::DayOfWeek day)
{
    for (QCalendarWidget *month : std::as_const(mMonths)) {
        month->setFirstDayOfWeek(day);
    }
}

void YearView::setToday(QDate today)
{
    mToday = today;
    refresh();
}

void YearView::selectDate(QDate date)
{
    if (date.year() != mYear) {
        setYear(date.year());
    }
    QCalendarWidget *month = monthCalendar(date.month());
    if (!month) {
        return;
    }
    const QSignalBlocker blocker(month);
    month->setSelectedDate(date);
    month->setFocus(Qt::OtherFocusReason);
}

int YearView::eventCount(QDate date) const
{
    return mCounts.value(date);
}

QCalendarWidget *YearView::monthCalendar(int month) const
{
    return month >= 1 && month <= 12 ? mMonths.at(month - 1) : nullptr;
}

void YearView::refresh()
{
    mRefreshTimer.stop();
    mCounts = eventCounts(mCalendar, mYear);
    for (int month = 1; month <= 12; ++month) {
        QCalendarWidget *calendarWidget = mMonths.at(month - 1);
        const QDate first(mYear, month, 1);
        const QSignalBlocker blocker(calendarWidget);
        calendarWidget->setDateRange(first, first.addMonths(1).addDays(-1));
        calendarWidget->setCurrentPage(mYear, month);
        // Today is selected in its month; other months select their first day, which the range keeps.
        calendarWidget->setSelectedDate(mToday.year() == mYear && mToday.month() == month ? mToday : first);
        calendarWidget->setDateTextFormat(QDate(), QTextCharFormat());
        for (QDate date = first; date.month() == month; date = date.addDays(1)) {
            const int count = mCounts.value(date);
            QTextCharFormat format;
            if (count > 0) {
                // Bold and underlined, not only colored.
                format.setFontWeight(QFont::Bold);
                format.setFontUnderline(true);
                format.setToolTip(i18ncp("@info:tooltip %2 is a date", "%2: %1 event", "%2: %1 events", count, QLocale().toString(date, QLocale::LongFormat)));
            } else {
                format.setToolTip(QLocale().toString(date, QLocale::LongFormat));
            }
            calendarWidget->setDateTextFormat(date, format);
        }
        mMonthLabels.at(month - 1)->setText(QLocale().standaloneMonthName(month));
    }
}

void YearView::calendarIncidenceAdded(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRefreshTimer.start();
}

void YearView::calendarIncidenceChanged(const KCalendarCore::Incidence::Ptr &incidence)
{
    Q_UNUSED(incidence)
    mRefreshTimer.start();
}

void YearView::calendarIncidenceDeleted(const KCalendarCore::Incidence::Ptr &incidence, const KCalendarCore::Calendar *calendar)
{
    Q_UNUSED(incidence)
    Q_UNUSED(calendar)
    mRefreshTimer.start();
}
} // namespace KMail

#include "moc_yearview.cpp"
