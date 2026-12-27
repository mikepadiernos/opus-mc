/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "dayview.h"
#include "eventtiming.h"

#include <KLocalizedString>

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimeZone>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr auto indexProperty = "opusmc_occurrence";
constexpr auto columnProperty = "opusmc_day";

double hoursInto(QDate day, const QDateTime &time)
{
    const QDateTime local = time.toTimeZone(QTimeZone::systemTimeZone());
    const qint64 days = day.daysTo(local.date());
    return days * 24.0 + local.time().msecsSinceStartOfDay() / 3600000.0;
}

QString timesText(const QDateTime &start, const QDateTime &end)
{
    return i18nc("@item start and end time of an event",
                 "%1–%2",
                 QLocale().toString(start.toTimeZone(QTimeZone::systemTimeZone()).time(), QLocale::ShortFormat),
                 QLocale().toString(end.toTimeZone(QTimeZone::systemTimeZone()).time(), QLocale::ShortFormat));
}

/** Within this many pixels of its bottom edge, dragging an event changes its end. */
constexpr int resizeMargin = 5;

bool sameOccurrence(const MonthModel::Occurrence &a, const MonthModel::Occurrence &b)
{
    const auto summary = [](const MonthModel::Occurrence &occurrence) {
        return occurrence.incidence ? occurrence.incidence->summary() : QString();
    };
    const auto uid = [](const MonthModel::Occurrence &occurrence) {
        return occurrence.incidence ? occurrence.incidence->uid() : QString();
    };
    return a.start == b.start && a.end == b.end && a.allDay == b.allDay && uid(a) == uid(b) && summary(a) == summary(b);
}
}

/** The days' names above their columns, when more than one day is shown. */
class DayHeader : public QWidget
{
public:
    explicit DayHeader(DayView *view)
        : QWidget(view)
        , mView(view)
    {
        setObjectName(u"dayHeader"_s);
        setFixedHeight(fontMetrics().height() + 8);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const int left = mView->gutter();
        const int width = mView->columnWidth();
        for (int column = 0; column < mView->mColumns.size(); ++column) {
            const QDate day = mView->mColumns.at(column).day;
            QFont font = this->font();
            const bool today = day == QDate::currentDate();
            font.setBold(today);
            painter.setFont(font);
            painter.setPen(palette().color(today ? QPalette::Highlight : QPalette::WindowText));
            painter.drawText(QRect(left + column * width, 0, width - 2, height()), Qt::AlignCenter, QLocale().toString(day, u"ddd d"_s));
        }
    }

private:
    DayView *const mView;
};

/** The whole-day events, in a row above their day. */
class DayAllDay : public QWidget
{
public:
    explicit DayAllDay(DayView *view)
        : QWidget(view)
    {
        setObjectName(u"dayAllDay"_s);
    }
};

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

    QSize sizeHint() const override
    {
        return {300, 24 * mView->hourHeight()};
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QWidget::resizeEvent(event);
        mView->placeButtons();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const int hour = mView->hourHeight();
        const int left = mView->gutter();
        const int width = mView->columnWidth();
        painter.setPen(palette().color(QPalette::Mid));
        for (int h = 0; h < 24; ++h) {
            const int y = h * hour;
            painter.drawLine(left, y, this->width(), y);
            painter.drawText(QRect(0, y, left - 6, fontMetrics().height()),
                             Qt::AlignRight | Qt::AlignTop,
                             QLocale().toString(QTime(h, 0), QLocale::ShortFormat));
        }
        // Lines between the days.
        for (int column = 1; column < mView->mColumns.size(); ++column) {
            const int x = left + column * width - 1;
            painter.drawLine(x, 0, x, height());
        }
        // Now, on today.
        for (int column = 0; column < mView->mColumns.size(); ++column) {
            if (mView->mColumns.at(column).day != QDate::currentDate()) {
                continue;
            }
            const int y = static_cast<int>(QTime::currentTime().msecsSinceStartOfDay() / 3600000.0 * hour);
            painter.setPen(QPen(palette().color(QPalette::Highlight), 2));
            const int start = left + column * width;
            painter.drawLine(start, y, mView->mColumns.size() == 1 ? this->width() : start + width - 2, y);
        }
        // The hours chosen for a new event.
        if ((mSelecting && mMoved) || mTitle) {
            QColor fill = palette().color(QPalette::Highlight);
            fill.setAlpha(60);
            painter.fillRect(selectionRect(), fill);
        }
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        cancelTitle();
        if (event->button() != Qt::LeftButton || mView->mColumns.isEmpty() || event->position().x() < mView->gutter()) {
            return;
        }
        mSelecting = true;
        mMoved = false;
        mPress = event->position().toPoint();
        mColumn = mView->columnAt(mPress.x());
        select(mPress.y());
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!mSelecting || !(event->buttons() & Qt::LeftButton)) {
            return;
        }
        if ((event->position().toPoint() - mPress).manhattanLength() >= QApplication::startDragDistance()) {
            mMoved = true;
        }
        select(static_cast<int>(event->position().y()));
        update();
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (!mSelecting || event->button() != Qt::LeftButton) {
            return;
        }
        mSelecting = false;
        if (mMoved) {
            showTitle();
        }
        update();
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == mTitle && event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
            cancelTitle();
            return true;
        }
        if (watched == mTitle && event->type() == QEvent::FocusOut) {
            // Clicking elsewhere leaves the new event out.
            QMetaObject::invokeMethod(this, &DayCanvas::cancelTitle, Qt::QueuedConnection);
        }
        return QWidget::eventFilter(watched, event);
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override
    {
        cancelTitle();
        mSelecting = false;
        if (mView->mColumns.isEmpty()) {
            return;
        }
        const int hour = std::clamp(static_cast<int>(event->position().y()) / mView->hourHeight(), 0, 23);
        const int column = std::clamp((static_cast<int>(event->position().x()) - mView->gutter()) / std::max(1, mView->columnWidth()),
                                      0,
                                      static_cast<int>(mView->mColumns.size()) - 1);
        Q_EMIT mView->newEventRequested(QDateTime(mView->mColumns.at(column).day, QTime(hour, 0), QTimeZone::systemTimeZone()));
    }

private:
    /** Selects the quarter hours from the press to @p y, at least one. */
    void select(int y)
    {
        const double hour = mView->hourHeight();
        const double from = std::min(mPress.y(), y) / hour;
        const double to = std::max(mPress.y(), y) / hour;
        mFrom = std::clamp(std::floor(from * 4) / 4, 0.0, 23.75);
        mTo = std::clamp(std::ceil(to * 4) / 4, mFrom + 0.25, 24.0);
    }

    [[nodiscard]] QRect selectionRect() const
    {
        const int hour = mView->hourHeight();
        const int width = mView->columnWidth();
        return QRect(mView->gutter() + mColumn * width, static_cast<int>(mFrom * hour), width - 2, static_cast<int>((mTo - mFrom) * hour));
    }

    void showTitle()
    {
        const QDate day = mView->mColumns.value(mColumn).day;
        const QDateTime start = EventTiming::timeAt(day, mFrom);
        const QDateTime end = EventTiming::timeAt(day, mTo);
        mTitle = new QLineEdit(this);
        mTitle->setObjectName(u"dayNewEventTitle"_s);
        mTitle->setPlaceholderText(i18nc("@info:placeholder %1 is a start and end time", "New event, %1", timesText(start, end)));
        mTitle->setAccessibleName(i18nc("@info:whatsthis %1 is a start and end time", "Title of a new event, %1", timesText(start, end)));
        mTitle->setToolTip(i18nc("@info:tooltip", "Type a title and press Enter to add the event, or Escape to leave it out"));
        const QRect area = selectionRect();
        mTitle->setGeometry(area.x(), area.y(), area.width(), std::max(area.height(), mTitle->sizeHint().height()));
        mTitle->installEventFilter(this);
        connect(mTitle, &QLineEdit::returnPressed, this, [this, start, end]() {
            const QString title = mTitle->text().simplified();
            if (title.isEmpty()) {
                return;
            }
            cancelTitle();
            QMetaObject::invokeMethod(
                mView,
                [view = QPointer<DayView>(mView), start, end, title]() {
                    if (view) {
                        Q_EMIT view->newEventTyped(start, end, title);
                    }
                },
                Qt::QueuedConnection);
        });
        mTitle->show();
        mTitle->setFocus(Qt::MouseFocusReason);
    }

    void cancelTitle()
    {
        if (mTitle) {
            mTitle->removeEventFilter(this);
            mTitle->hide();
            mTitle->deleteLater();
            mTitle = nullptr;
            update();
        }
    }

    DayView *const mView;
    bool mSelecting = false;
    bool mMoved = false;
    QPoint mPress;
    int mColumn = 0;
    double mFrom = 0;
    double mTo = 0;
    QLineEdit *mTitle = nullptr;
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
    , mHeader(new DayHeader(this))
    , mAllDay(new DayAllDay(this))
    , mScroll(new QScrollArea(this))
    , mCanvas(new DayCanvas(this))
{
    setObjectName(u"dayView"_s);
    setAccessibleName(i18nc("@info:whatsthis", "Day"));
    // Focus lands here from column navigation; Tab then moves through the events.
    setFocusPolicy(Qt::StrongFocus);
    mHeader->hide();
    mAllDay->hide();
    mScroll->setWidget(mCanvas);
    mScroll->setWidgetResizable(true);
    mScroll->setFrameShape(QFrame::NoFrame);
    mScroll->setFocusPolicy(Qt::NoFocus);
    mCanvas->setMinimumHeight(24 * hourHeight());
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    layout->addWidget(mHeader);
    layout->addWidget(mAllDay);
    layout->addWidget(mScroll, 1);
}

DayView::~DayView() = default;

int DayView::hourHeight() const
{
    return fontMetrics().height() * 3;
}

int DayView::gutter() const
{
    return fontMetrics().horizontalAdvance(QLocale().toString(QTime(23, 0), QLocale::ShortFormat)) + 12;
}

int DayView::columnWidth() const
{
    // The hours set the width, so the header and whole-day row line up above them past the scroll bar.
    const int count = std::max(1, static_cast<int>(mColumns.size()));
    return std::max(40, (mCanvas->width() - gutter() - 4) / count);
}

QDate DayView::day() const
{
    return mColumns.isEmpty() ? QDate() : mColumns.constFirst().day;
}

QList<QDate> DayView::days() const
{
    QList<QDate> result;
    for (const Column &column : mColumns) {
        result.append(column.day);
    }
    return result;
}

QToolButton *DayView::makeButton(int column, int index, const MonthModel::Occurrence &occurrence, QWidget *parent)
{
    auto button = new QToolButton(parent);
    button->setProperty(indexProperty, index);
    button->setProperty(columnProperty, column);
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
    QString accessibleName = i18nc("@info:whatsthis time then title of an event", "%1, %2", when, title);
    if (mColumns.size() > 1) {
        // Several days are shown, so the name says which.
        accessibleName = i18nc("@info:whatsthis day, then time and title of an event", "%1, %2", QLocale().toString(mColumns.at(column).day), accessibleName);
    }
    button->setAccessibleName(accessibleName);
    connect(button, &QToolButton::clicked, this, [this, column, index]() {
        const QDate day = mColumns.value(column).day;
        setCurrent(day, index);
        Q_EMIT occurrenceChosen(day, index);
    });
    button->installEventFilter(this);
    // Timed events show where dragging changes their end.
    button->setMouseTracking(parent == mCanvas);
    return button;
}

int DayView::columnAt(int x) const
{
    return std::clamp((x - gutter()) / std::max(1, columnWidth()), 0, std::max(0, static_cast<int>(mColumns.size()) - 1));
}

const DayView::Placement *DayView::placementOf(int column, int index) const
{
    if (column < 0 || column >= mColumns.size()) {
        return nullptr;
    }
    for (const Placement &placement : mColumns.at(column).placements) {
        if (placement.index == index) {
            return &placement;
        }
    }
    return nullptr;
}

void DayView::reportRetimed(QDate day, int index, const QDateTime &start, const QDateTime &end)
{
    // After the mouse or key event is done, as saving may ask a question first.
    QMetaObject::invokeMethod(
        this,
        [this, day, index, start, end]() {
            Q_EMIT occurrenceRetimed(day, index, start, end);
        },
        Qt::QueuedConnection);
}

void DayView::dragTo(const QPoint &position)
{
    const Placement *placement = placementOf(mDrag.column, mDrag.index);
    if (!placement) {
        return;
    }
    const Column &column = mColumns.at(mDrag.column);
    const MonthModel::Occurrence &occurrence = column.occurrences.at(mDrag.index);
    const int hour = hourHeight();
    const double moved = double(position.y() - mDrag.press.y()) / hour;
    const QString title = occurrence.incidence && !occurrence.incidence->summary().isEmpty() ? occurrence.incidence->summary()
                                                                                             : i18nc("@item an event without a title", "(No title)");
    QRect geometry = mDrag.button->geometry();
    if (mDrag.resize) {
        const double endHour = std::max(EventTiming::snapped(placement->endHour + moved), placement->startHour + EventTiming::stepMinutes / 60.0);
        mDrag.start = occurrence.start;
        mDrag.end = EventTiming::timeAt(column.day, endHour);
        geometry.setHeight(std::max(static_cast<int>((endHour - placement->startHour) * hour) - 1, 4));
    } else {
        const int target = columnAt(position.x());
        const double length = placement->endHour - placement->startHour;
        const double startHour = std::clamp(EventTiming::snapped(placement->startHour + moved), 0.0, std::max(0.0, 24.0 - std::max(length, 0.25)));
        const qint64 shift = std::llround((startHour - placement->startHour) * 3600000.0);
        const qint64 days = column.day.daysTo(mColumns.at(target).day);
        mDrag.start = occurrence.start.addMSecs(shift).addDays(days);
        mDrag.end = (occurrence.end.isValid() ? occurrence.end : occurrence.start).addMSecs(shift).addDays(days);
        geometry = QRect(gutter() + target * columnWidth(), static_cast<int>(startHour * hour), columnWidth() - 2, geometry.height());
    }
    mDrag.button->setGeometry(geometry);
    mDrag.button->setText(i18nc("@item time then title of an event", "%1 %2", timesText(mDrag.start, mDrag.end), title));
}

void DayView::finishDrag(bool apply)
{
    const Drag drag = mDrag;
    mDrag = {};
    if (!drag.button) {
        return;
    }
    drag.button->setText(drag.text);
    placeButtons();
    const Column &column = mColumns.at(drag.column);
    const MonthModel::Occurrence &occurrence = column.occurrences.at(drag.index);
    if (apply && drag.start.isValid() && (drag.start != occurrence.start || drag.end != occurrence.end)) {
        reportRetimed(column.day, drag.index, drag.start, drag.end);
    }
}

bool DayView::nudge(QToolButton *button, const QKeyEvent *event)
{
    if (!(event->modifiers() & Qt::AltModifier)) {
        return false;
    }
    const int columnIndex = button->property(columnProperty).toInt();
    const int index = button->property(indexProperty).toInt();
    if (columnIndex < 0 || columnIndex >= mColumns.size() || index < 0 || index >= mColumns.at(columnIndex).occurrences.size()) {
        return false;
    }
    const Column &column = mColumns.at(columnIndex);
    const MonthModel::Occurrence &occurrence = column.occurrences.at(index);
    QDateTime start = occurrence.start;
    QDateTime end = occurrence.end.isValid() ? occurrence.end : occurrence.start;
    const qint64 step = qint64(EventTiming::stepMinutes) * 60;
    const bool resize = event->modifiers() & Qt::ShiftModifier;
    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_Down: {
        const qint64 by = event->key() == Qt::Key_Up ? -step : step;
        if (resize) {
            end = end.addSecs(by);
            if (start.secsTo(end) < step) {
                return true;
            }
        } else {
            start = start.addSecs(by);
            end = end.addSecs(by);
        }
        break;
    }
    case Qt::Key_Left:
    case Qt::Key_Right:
        if (resize) {
            return false;
        }
        start = start.addDays(event->key() == Qt::Key_Left ? -1 : 1);
        end = end.addDays(event->key() == Qt::Key_Left ? -1 : 1);
        break;
    default:
        return false;
    }
    reportRetimed(column.day, index, start, end);
    return true;
}

bool DayView::sameAsShown(const QList<QDate> &days, const QList<QList<MonthModel::Occurrence>> &occurrences) const
{
    if (days.size() != mColumns.size()) {
        return false;
    }
    for (int column = 0; column < mColumns.size(); ++column) {
        const Column &shown = mColumns.at(column);
        const QList<MonthModel::Occurrence> &given = occurrences.at(column);
        if (shown.day != days.at(column) || shown.occurrences.size() != given.size()) {
            return false;
        }
        for (int i = 0; i < given.size(); ++i) {
            if (!sameOccurrence(shown.occurrences.at(i), given.at(i))) {
                return false;
            }
        }
    }
    return true;
}

void DayView::setOccurrences(QDate day, const QList<MonthModel::Occurrence> &occurrences)
{
    setDays({day}, {occurrences});
}

void DayView::setDays(const QList<QDate> &days, const QList<QList<MonthModel::Occurrence>> &occurrences)
{
    Q_ASSERT(days.size() == occurrences.size());
    if (sameAsShown(days, occurrences)) {
        return;
    }
    const bool newDays = days != this->days();
    // A button may be reporting its click while the days change, so it goes once that is done.
    for (const Column &column : std::as_const(mColumns)) {
        for (QToolButton *button : column.buttons) {
            button->hide();
            button->deleteLater();
        }
    }
    mColumns.clear();
    for (int column = 0; column < days.size(); ++column) {
        mColumns.append({days.at(column), occurrences.at(column), layOut(occurrences.at(column), days.at(column)), {}});
    }
    bool anyAllDay = false;
    for (int column = 0; column < mColumns.size(); ++column) {
        Column &shown = mColumns[column];
        for (int i = 0; i < shown.occurrences.size(); ++i) {
            const MonthModel::Occurrence &occurrence = shown.occurrences.at(i);
            anyAllDay = anyAllDay || occurrence.allDay;
            QToolButton *button = makeButton(column, i, occurrence, occurrence.allDay ? static_cast<QWidget *>(mAllDay) : static_cast<QWidget *>(mCanvas));
            shown.buttons.append(button);
            // Timed events not placed, such as ones that end as the day starts, are not shown.
            const bool placed = std::any_of(shown.placements.cbegin(), shown.placements.cend(), [i](const Placement &placement) {
                return placement.index == i;
            });
            button->setVisible(occurrence.allDay || placed);
        }
    }
    if (anyAllDay) {
        int height = 0;
        for (const Column &column : std::as_const(mColumns)) {
            for (const QToolButton *button : column.buttons) {
                height = std::max(height, button->sizeHint().height());
            }
        }
        mAllDay->setFixedHeight(height + 2);
    }
    mAllDay->setVisible(anyAllDay);
    mHeader->setVisible(mColumns.size() > 1);
    placeButtons();
    mHeader->update();
    mCanvas->update();
    if (newDays) {
        // The first event, or the start of a working day.
        int first = 8;
        for (const Column &column : std::as_const(mColumns)) {
            for (const Placement &placement : column.placements) {
                first = std::min(first, static_cast<int>(placement.startHour));
            }
        }
        scrollToHour(first);
    }
}

void DayView::placeButtons()
{
    const int left = gutter();
    const int dayWidth = columnWidth();
    const int hour = hourHeight();
    for (int column = 0; column < mColumns.size(); ++column) {
        const Column &shown = mColumns.at(column);
        const int dayLeft = left + column * dayWidth;
        for (const Placement &placement : shown.placements) {
            QToolButton *button = shown.buttons.value(placement.index);
            if (!button) {
                continue;
            }
            const int width = dayWidth / placement.columns;
            const int top = static_cast<int>(placement.startHour * hour);
            const int height = std::max(static_cast<int>((placement.endHour - placement.startHour) * hour), static_cast<int>(minimumHours * hour)) - 1;
            button->setGeometry(dayLeft + placement.column * width, top, width - 2, height);
        }
        // Whole-day events share their day's width in one row.
        QList<QToolButton *> allDay;
        for (int i = 0; i < shown.occurrences.size(); ++i) {
            if (shown.occurrences.at(i).allDay) {
                allDay.append(shown.buttons.value(i));
            }
        }
        for (int i = 0; i < allDay.size(); ++i) {
            const int width = dayWidth / static_cast<int>(allDay.size());
            allDay.at(i)->setGeometry(dayLeft + i * width, 1, width - 2, mAllDay->height() - 2);
        }
    }
    mHeader->update();
}

void DayView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    placeButtons();
}

void DayView::setCurrent(int index)
{
    setCurrent(day(), index);
}

void DayView::setCurrent(QDate day, int index)
{
    for (const Column &column : std::as_const(mColumns)) {
        for (int i = 0; i < column.buttons.size(); ++i) {
            column.buttons.at(i)->setChecked(column.day == day && i == index);
        }
    }
}

QToolButton *DayView::button(int index) const
{
    return mColumns.isEmpty() ? nullptr : mColumns.constFirst().buttons.value(index);
}

QToolButton *DayView::button(QDate day, int index) const
{
    for (const Column &column : mColumns) {
        if (column.day == day) {
            return column.buttons.value(index);
        }
    }
    return nullptr;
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
    const int column = button->property(columnProperty).toInt();
    const QDate day = mColumns.value(column).day;
    const bool timed = button->parentWidget() == mCanvas && !mColumns.value(column).occurrences.value(index).allDay;
    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        const auto mouse = static_cast<QMouseEvent *>(event);
        if (timed && mouse->button() == Qt::LeftButton) {
            mDrag = {};
            mDrag.button = button;
            mDrag.column = column;
            mDrag.index = index;
            mDrag.press = button->mapTo(mCanvas, mouse->position().toPoint());
            mDrag.resize = mouse->position().y() >= button->height() - resizeMargin;
        }
        break;
    }
    case QEvent::MouseMove: {
        const auto mouse = static_cast<QMouseEvent *>(event);
        if (!timed) {
            break;
        }
        if (!(mouse->buttons() & Qt::LeftButton)) {
            if (mouse->position().y() >= button->height() - resizeMargin) {
                button->setCursor(Qt::SizeVerCursor);
            } else {
                button->unsetCursor();
            }
            break;
        }
        if (mDrag.button != button) {
            break;
        }
        const QPoint position = button->mapTo(mCanvas, mouse->position().toPoint());
        if (!mDrag.active) {
            if ((position - mDrag.press).manhattanLength() < QApplication::startDragDistance()) {
                break;
            }
            mDrag.active = true;
            mDrag.text = button->text();
            button->setDown(false);
            button->raise();
        }
        dragTo(position);
        return true;
    }
    case QEvent::MouseButtonRelease:
        if (mDrag.button == button && mDrag.active) {
            finishDrag(true);
            return true;
        }
        mDrag = {};
        break;
    case QEvent::MouseButtonDblClick:
        setCurrent(day, index);
        Q_EMIT occurrenceChosen(day, index);
        Q_EMIT occurrenceActivated(day, index);
        return true;
    case QEvent::KeyPress: {
        const auto keyEvent = static_cast<QKeyEvent *>(event);
        const int key = keyEvent->key();
        if (key == Qt::Key_Escape && mDrag.active) {
            finishDrag(false);
            return true;
        }
        if (timed && nudge(button, keyEvent)) {
            setCurrent(day, index);
            return true;
        }
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            setCurrent(day, index);
            Q_EMIT occurrenceChosen(day, index);
            Q_EMIT occurrenceActivated(day, index);
            return true;
        }
        break;
    }
    case QEvent::FocusIn:
        // Moving with Tab chooses the event, as clicking does.
        setCurrent(day, index);
        Q_EMIT occurrenceChosen(day, index);
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}
} // namespace KMail

#include "moc_dayview.cpp"
