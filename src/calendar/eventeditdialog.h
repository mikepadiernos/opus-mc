/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include <KCalendarCore/Event>

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDateTimeEdit;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

namespace KMail
{
/**
 * Creates or edits an event (#309): title, all-day, start and end, location,
 * description, and, for a new event, the calendar it goes to. The changes go
 * into a copy, which the Calendar workspace saves through Akonadi.
 */
class EventEditDialog : public QDialog
{
    Q_OBJECT
public:
    /**
     * Edits @p event; a new event is one that is not stored yet, offered the
     * @p calendars that take events, starting with @p preferred.
     */
    EventEditDialog(const KCalendarCore::Event::Ptr &event,
                    bool isNew,
                    const Akonadi::Collection::List &calendars = {},
                    Akonadi::Collection::Id preferred = -1,
                    QWidget *parent = nullptr);
    ~EventEditDialog() override;

    /** Returns a copy of the event with the entered values. */
    [[nodiscard]] KCalendarCore::Event::Ptr editedEvent() const;
    /** Returns the calendar chosen for a new event. */
    [[nodiscard]] Akonadi::Collection chosenCalendar() const;

    /** Returns a new event on @p day: an hour from the next whole hour when @p day is today, else 09:00. */
    [[nodiscard]] static KCalendarCore::Event::Ptr newEvent(QDate day, const QDateTime &now);

private:
    void updateState();
    void allDayChanged(bool allDay);

    const KCalendarCore::Event::Ptr mEvent;
    const Akonadi::Collection::List mCalendars;
    QLineEdit *const mTitle;
    QCheckBox *const mAllDay;
    QDateTimeEdit *const mStart;
    QDateTimeEdit *const mEnd;
    QLineEdit *const mLocation;
    QPlainTextEdit *const mDescription;
    QComboBox *const mCalendar;
    QLabel *const mProblem;
    QPushButton *mSave = nullptr;
    qint64 mLengthSeconds = 0;
    bool mAdjusting = false;
};
} // namespace KMail
