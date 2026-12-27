/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "monthmodel.h"

#include <QDate>
#include <QList>
#include <QWidget>

class QKeyEvent;
class QScrollArea;
class QToolButton;

namespace KMail
{
class DayCanvas;
class DayHeader;
class DayAllDay;

/**
 * One or more days hour by hour: one day for the Day view (#372), a week or
 * work week side by side for the Week views (#453). Whole-day events sit in a
 * row above their day, timed events are blocks from their start to their end,
 * and events at the same time sit side by side. Each event is a button, so
 * Tab moves between them and screen readers name them with their time and
 * title, and their day when several days are shown. Choosing one reports its
 * day and its position in that day's occurrences; double-clicking an empty
 * hour asks for a new event there.
 *
 * Timed events can be changed in place (#523): dragged to another time or
 * day, or by their bottom edge to another end, in quarter hours, and with
 * Alt and the arrow keys. Dragging across empty hours offers a title field
 * for a new event there.
 */
class DayView : public QWidget
{
    Q_OBJECT
public:
    /** Where a timed event sits: hours from the start of its day, and its column among those at the same time. */
    struct Placement {
        /** Position in the day's occurrences. */
        int index = -1;
        double startHour = 0;
        double endHour = 0;
        int column = 0;
        int columns = 1;
    };

    /** The shortest time a block is drawn for, so short events stay readable. */
    static constexpr double minimumHours = 0.5;

    /**
     * Returns where the timed occurrences of @p day sit. Events that overlap,
     * directly or through others, share columns; each takes the first free
     * one. Parts outside the day are cut off. Whole-day events are left out.
     */
    [[nodiscard]] static QList<Placement> layOut(const QList<MonthModel::Occurrence> &occurrences, QDate day);

    explicit DayView(QWidget *parent = nullptr);
    ~DayView() override;

    /** Shows @p occurrences of @p day alone, as MonthModel::occurrencesOn() lists them. */
    void setOccurrences(QDate day, const QList<MonthModel::Occurrence> &occurrences);
    /**
     * Shows @p days side by side, each with its occurrences at the same
     * position in @p occurrences. When the days and their events are the ones
     * shown already, the buttons are kept, so focus and the choice stay.
     */
    void setDays(const QList<QDate> &days, const QList<QList<MonthModel::Occurrence>> &occurrences);
    /** The first day shown. */
    [[nodiscard]] QDate day() const;
    [[nodiscard]] QList<QDate> days() const;

    /** Marks the occurrence at @p index on the first day shown as chosen, without reporting it. */
    void setCurrent(int index);
    /** Marks the occurrence at @p index on @p day as chosen, without reporting it; -1 for none. */
    void setCurrent(QDate day, int index);
    /** Returns the button of the occurrence at @p index on the first day shown, or nullptr. */
    [[nodiscard]] QToolButton *button(int index) const;
    /** Returns the button of the occurrence at @p index on @p day, or nullptr. */
    [[nodiscard]] QToolButton *button(QDate day, int index) const;
    /** Scrolls so that @p hour is at the top. */
    void scrollToHour(int hour);
    [[nodiscard]] int hourHeight() const;

Q_SIGNALS:
    /** The occurrence at @p index on @p day was chosen. */
    void occurrenceChosen(QDate day, int index);
    /** The occurrence at @p index on @p day was activated, by double-click or Enter. */
    void occurrenceActivated(QDate day, int index);
    /** An empty hour was double-clicked; @p time is that hour on its day. */
    void newEventRequested(const QDateTime &time);
    /** The occurrence at @p index on @p day was moved or resized to run from @p start to @p end. */
    void occurrenceRetimed(QDate day, int index, const QDateTime &start, const QDateTime &end);
    /** A title was typed for a new event over empty hours, from @p start to @p end. */
    void newEventTyped(const QDateTime &start, const QDateTime &end, const QString &title);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    friend class DayCanvas;
    friend class DayHeader;
    friend class DayAllDay;

    /** One day's events and where they sit. */
    struct Column {
        QDate day;
        QList<MonthModel::Occurrence> occurrences;
        QList<Placement> placements;
        QList<QToolButton *> buttons;
    };

    /** A timed event being dragged to another time, or by its bottom edge. */
    struct Drag {
        QToolButton *button = nullptr;
        int column = -1;
        int index = -1;
        /** Where the press was, in the hours' coordinates. */
        QPoint press;
        bool resize = false;
        bool active = false;
        QString text;
        QDateTime start;
        QDateTime end;
    };

    QToolButton *makeButton(int column, int index, const MonthModel::Occurrence &occurrence, QWidget *parent);
    /** The day column under @p x, in the hours' coordinates. */
    [[nodiscard]] int columnAt(int x) const;
    [[nodiscard]] const Placement *placementOf(int column, int index) const;
    /** Follows the dragged event to @p position, in the hours' coordinates. */
    void dragTo(const QPoint &position);
    /** Ends the drag, reporting the new times with @p apply. */
    void finishDrag(bool apply);
    /** Moves or resizes the event of @p button for Alt and an arrow key; returns whether it did. */
    bool nudge(QToolButton *button, const QKeyEvent *event);
    /** Reports new times once the event that asked for them is done. */
    void reportRetimed(QDate day, int index, const QDateTime &start, const QDateTime &end);
    /** The left edge of the day columns and each column's width, in the hours' coordinates. */
    [[nodiscard]] int gutter() const;
    [[nodiscard]] int columnWidth() const;
    void placeButtons();
    [[nodiscard]] bool sameAsShown(const QList<QDate> &days, const QList<QList<MonthModel::Occurrence>> &occurrences) const;

    QList<Column> mColumns;
    Drag mDrag;
    DayHeader *const mHeader;
    DayAllDay *const mAllDay;
    QScrollArea *const mScroll;
    DayCanvas *const mCanvas;
};
} // namespace KMail
