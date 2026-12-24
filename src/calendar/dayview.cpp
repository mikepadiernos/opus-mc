/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "dayview.h"

#include <KLocalizedString>

#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimeZone>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto indexProperty = "opusmc_occurrence";

double hoursInto(QDate day, const QDateTime &time)
{
    const QDateTime local = time.toTimeZone(QTimeZone::systemTimeZone());
    const qint64 days = day.daysTo(local.date());
    return days * 24.0 + local.time().msecsSinceStartOfDay() / 3600000.0;
}
}

/** The hours: their lines and labels, with the timed events' buttons placed on them. */
class DayCanvas : public QWidget
{
public:
    explicit DayCanvas(DayView *view)
        : QWidget(view)
        , mView(view)
    {
        setObjectName(u"dayCanvas"_s);
        setAccessibleName(i18nc("@info:whatsthis", "Hours of the day"));
    }

    int gutter() const
    {
        return fontMetrics().horizontalAdvance(QLocale().toString(QTime(23, 0), QLocale::ShortFormat)) + 12;
    }

    QSize sizeHint() const override
    {
        return {300, 24 * mView->hourHeight()};
    }

    void placeButtons()
    {
        const int left = gutter();
        const int width = std::max(40, this->width() - left - 4);
        const int hour = mView->hourHeight();
        for (const DayView::Placement &placement : std::as_const(mView->mPlacements)) {
            QToolButton *button = mView->mButtons.value(placement.index);
            if (!button) {
                continue;
            }
            const int columnWidth = width / placement.columns;
            const int top = static_cast<int>(placement.startHour * hour);
            const int height = std::max(static_cast<int>((placement.endHour - placement.startHour) * hour), static_cast<int>(DayView::minimumHours * hour)) - 1;
            button->setGeometry(left + placement.column * columnWidth, top, columnWidth - 2, height);
        }
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        placeButtons();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const int hour = mView->hourHeight();
        const int left = gutter();
        painter.setPen(palette().color(QPalette::Mid));
        for (int h = 0; h < 24; ++h) {
            const int y = h * hour;
            painter.drawLine(left, y, width(), y);
            painter.drawText(QRect(0, y, left - 6, fontMetrics().height()),
                             Qt::AlignRight | Qt::AlignTop,
                             QLocale().toString(QTime(h, 0), QLocale::ShortFormat));
        }
        // Now, on today.
        if (mView->day() == QDate::currentDate()) {
            const int y = static_cast<int>(QTime::currentTime().msecsSinceStartOfDay() / 3600000.0 * hour);
            painter.setPen(QPen(palette().color(QPalette::Highlight), 2));
            painter.drawLine(left, y, width(), y);
        }
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        const int hour = std::clamp(static_cast<int>(event->position().y()) / mView->hourHeight(), 0, 23);
        Q_EMIT mView->newEventRequested(QDateTime(mView->day(), QTime(hour, 0), QTimeZone::systemTimeZone()));
    }

private:
    DayView *const mView;
};

QList<DayView::Placement> DayView::layOut(const QList<MonthModel::Occurrence> &occurrences, QDate day)
{
    QList<Placement> placements;
    for (int i = 0; i < occurrences.size(); ++i) {
        const MonthModel::Occurrence &occurrence = occurrences.at(i);
        if (occurrence.allDay || !occurrence.start.isValid()) {
            continue;
        }
        const double start = hoursInto(day, occurrence.start);
        const double end = hoursInto(day, occurrence.end.isValid() ? occurrence.end : occurrence.start);
        // Not on this day: it starts after it, or ended by its start, such as an event that ends at midnight.
        if (start >= 24.0 || (start < 0.0 && end <= 0.0)) {
            continue;
        }
        Placement placement;
        placement.index = i;
        placement.startHour = std::clamp(start, 0.0, 24.0);
        placement.endHour = std::clamp(end, placement.startHour, 24.0);
        placements.append(placement);
    }
    std::sort(placements.begin(), placements.end(), [](const Placement &a, const Placement &b) {
        return a.startHour != b.startHour ? a.startHour < b.startHour : a.endHour > b.endHour;
    });
    // Groups of events that overlap, directly or through others, share their columns.
    const auto drawnEnd = [](const Placement &placement) {
        return std::max(placement.endHour, placement.startHour + minimumHours);
    };
    int groupStart = 0;
    double groupEnd = -1;
    QList<double> columnEnds;
    const auto closeGroup = [&](int end) {
        for (int i = groupStart; i < end; ++i) {
            placements[i].columns = static_cast<int>(columnEnds.size());
        }
    };
    for (int i = 0; i < placements.size(); ++i) {
        Placement &placement = placements[i];
        if (placement.startHour >= groupEnd) {
            closeGroup(i);
            groupStart = i;
            columnEnds.clear();
        }
        int column = 0;
        while (column < columnEnds.size() && columnEnds.at(column) > placement.startHour) {
            ++column;
        }
        if (column == columnEnds.size()) {
            columnEnds.append(0);
        }
        columnEnds[column] = drawnEnd(placement);
        placement.column = column;
        groupEnd = std::max(groupEnd, drawnEnd(placement));
    }
    closeGroup(static_cast<int>(placements.size()));
    return placements;
}

DayView::DayView(QWidget *parent)
    : QWidget(parent)
    , mAllDay(new QWidget(this))
    , mAllDayLayout(new QHBoxLayout(mAllDay))
    , mScroll(new QScrollArea(this))
    , mCanvas(new DayCanvas(this))
{
    setObjectName(u"dayView"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Day"));
    // Focus lands here from column navigation; Tab then moves through the events.
    setFocusPolicy(Qt::StrongFocus);
    mAllDay->setObjectName(u"dayAllDay"_s);
    mAllDayLayout->setContentsMargins({});
    mScroll->setWidget(mCanvas);
    mScroll->setWidgetResizable(true);
    mScroll->setFrameShape(QFrame::NoFrame);
    mScroll->setFocusPolicy(Qt::NoFocus);
    mCanvas->setMinimumHeight(24 * hourHeight());
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(mAllDay);
    layout->addWidget(mScroll, 1);
}

DayView::~DayView() = default;

int DayView::hourHeight() const
{
    return fontMetrics().height() * 3;
}

QDate DayView::day() const
{
    return mDay;
}

QToolButton *DayView::makeButton(int index, const MonthModel::Occurrence &occurrence, QWidget *parent)
{
    auto button = new QToolButton(parent);
    button->setProperty(indexProperty, index);
    button->setCheckable(true);
    button->setAutoRaise(false);
    button->setFocusPolicy(Qt::StrongFocus);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    const QString title = occurrence.incidence && !occurrence.incidence->summary().isEmpty() ? occurrence.incidence->summary()
                                                                                             : i18nc("@item an event without a title", "(No title)");
    QString when;
    if (occurrence.allDay) {
        when = i18nc("@item an event lasting whole days", "All day");
    } else {
        const QDateTime start = occurrence.start.toTimeZone(QTimeZone::systemTimeZone());
        const QDateTime end = (occurrence.end.isValid() ? occurrence.end : occurrence.start).toTimeZone(QTimeZone::systemTimeZone());
        when = i18nc("@item start and end time of an event",
                     "%1–%2",
                     QLocale().toString(start.time(), QLocale::ShortFormat),
                     QLocale().toString(end.time(), QLocale::ShortFormat));
    }
    button->setText(occurrence.allDay ? title : i18nc("@item time then title of an event", "%1 %2", when, title));
    button->setToolTip(i18nc("@info:tooltip time then title of an event", "%1\n%2", when, title));
    button->setAccessibleName(i18nc("@info:whatsthis time then title of an event", "%1, %2", when, title));
    connect(button, &QToolButton::clicked, this, [this, index]() {
        setCurrent(index);
        Q_EMIT occurrenceChosen(index);
    });
    button->installEventFilter(this);
    return button;
}

void DayView::setOccurrences(QDate day, const QList<MonthModel::Occurrence> &occurrences)
{
    const bool newDay = day != mDay;
    mDay = day;
    mOccurrences = occurrences;
    while (QLayoutItem *item = mAllDayLayout->takeAt(0)) {
        delete item;
    }
    qDeleteAll(mButtons);
    mButtons.clear();
    for (int i = 0; i < occurrences.size(); ++i) {
        const MonthModel::Occurrence &occurrence = occurrences.at(i);
        mButtons.append(makeButton(i, occurrence, occurrence.allDay ? mAllDay : static_cast<QWidget *>(mCanvas)));
        if (occurrence.allDay) {
            mAllDayLayout->addWidget(mButtons.constLast());
        }
    }
    mAllDayLayout->addStretch();
    mPlacements = layOut(occurrences, day);
    // Timed events not placed, such as ones that end as the day starts, are not shown.
    for (int i = 0; i < mButtons.size(); ++i) {
        const bool placed = std::any_of(mPlacements.cbegin(), mPlacements.cend(), [i](const Placement &placement) {
            return placement.index == i;
        });
        mButtons.at(i)->setVisible(occurrences.at(i).allDay || placed);
    }
    mAllDay->setVisible(std::any_of(occurrences.cbegin(), occurrences.cend(), [](const MonthModel::Occurrence &occurrence) {
        return occurrence.allDay;
    }));
    mCanvas->placeButtons();
    mCanvas->update();
    mCurrent = -1;
    if (newDay) {
        // The first event, or the start of a working day.
        int first = 8;
        for (const Placement &placement : std::as_const(mPlacements)) {
            first = std::min(first, static_cast<int>(placement.startHour));
        }
        scrollToHour(first);
    }
}

void DayView::setCurrent(int index)
{
    mCurrent = index;
    for (int i = 0; i < mButtons.size(); ++i) {
        mButtons.at(i)->setChecked(i == index);
    }
}

QToolButton *DayView::button(int index) const
{
    return mButtons.value(index);
}

void DayView::scrollToHour(int hour)
{
    mScroll->verticalScrollBar()->setValue(std::clamp(hour, 0, 23) * hourHeight());
}

bool DayView::eventFilter(QObject *watched, QEvent *event)
{
    auto button = qobject_cast<QToolButton *>(watched);
    if (!button) {
        return QWidget::eventFilter(watched, event);
    }
    const int index = button->property(indexProperty).toInt();
    switch (event->type()) {
    case QEvent::MouseButtonDblClick:
        setCurrent(index);
        Q_EMIT occurrenceChosen(index);
        Q_EMIT occurrenceActivated(index);
        return true;
    case QEvent::KeyPress: {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            setCurrent(index);
            Q_EMIT occurrenceChosen(index);
            Q_EMIT occurrenceActivated(index);
            return true;
        }
        break;
    }
    case QEvent::FocusIn:
        // Moving with Tab chooses the event, as clicking does.
        setCurrent(index);
        Q_EMIT occurrenceChosen(index);
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}
} // namespace KMail

#include "moc_dayview.cpp"
