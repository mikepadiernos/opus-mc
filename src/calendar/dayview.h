/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "monthmodel.h"

#include <QDate>
#include <QList>
#include <QWidget>

class QHBoxLayout;
class QScrollArea;
class QToolButton;

namespace KMail
{
class DayCanvas;

/**
 * One day hour by hour (#372): whole-day events in a row above, timed events
 * as blocks from their start to their end, with events at the same time side
 * by side. Each event is a button, so Tab moves between them and screen
 * readers name them with their time and title. Choosing one reports its
 * position in the occurrences shown; double-clicking an empty hour asks for a
 * new event there.
 */
class DayView : public QWidget
{
    Q_OBJECT
public:
    /** Where a timed event sits: hours from the start of the day, and its column among those at the same time. */
    struct Placement {
        /** Position in the occurrences shown. */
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

    /** Shows @p occurrences of @p day, as MonthModel::occurrencesOn() lists them. */
    void setOccurrences(QDate day, const QList<MonthModel::Occurrence> &occurrences);
    [[nodiscard]] QDate day() const;
    /** Marks @p index as chosen, without reporting it. */
    void setCurrent(int index);
    /** Returns the button of the occurrence at @p index, or nullptr. */
    [[nodiscard]] QToolButton *button(int index) const;
    /** Scrolls so that @p hour is at the top. */
    void scrollToHour(int hour);
    [[nodiscard]] int hourHeight() const;

Q_SIGNALS:
    /** The occurrence at @p index was chosen. */
    void occurrenceChosen(int index);
    /** The occurrence at @p index was activated, by double-click or Enter. */
    void occurrenceActivated(int index);
    /** An empty hour was double-clicked; @p time is that hour on the day shown. */
    void newEventRequested(const QDateTime &time);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    friend class DayCanvas;
    QToolButton *makeButton(int index, const MonthModel::Occurrence &occurrence, QWidget *parent);

    QDate mDay;
    QList<MonthModel::Occurrence> mOccurrences;
    QList<Placement> mPlacements;
    QList<QToolButton *> mButtons;
    QWidget *const mAllDay;
    QHBoxLayout *const mAllDayLayout;
    QScrollArea *const mScroll;
    DayCanvas *const mCanvas;
    int mCurrent = -1;
};
} // namespace KMail
