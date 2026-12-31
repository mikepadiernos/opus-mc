/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>

#include "invitations.h"
#include "repeatrule.h"

#include <KCalendarCore/Event>

#include <QDateTime>
#include <QDialog>
#include <QList>

#include <functional>
#include <optional>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QDateTimeEdit;
class QFormLayout;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QVBoxLayout;

namespace KMail
{
/**
 * Creates or edits an event (#309): title, all-day, start and end, location,
 * repeat rule and reminders (#334, #454), who is invited (#454), description,
 * and, for a new event, the calendar it goes to. The changes go into a copy,
 * which the Calendar workspace saves through Akonadi. A repeat rule or
 * reminders the dialog cannot show are kept unless another choice is made.
 * Saving a change to who is invited asks first, naming who will be told.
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

    /**
     * Returns a copy of the event with the entered values. Times the user did
     * not change are left as they were; changed ones keep the event's own time
     * zone, or stay floating (#602).
     */
    [[nodiscard]] KCalendarCore::Event::Ptr editedEvent() const;

    /** Starts the date pickers' weeks on @p day (#372); by default the locale's. */
    void setFirstDayOfWeek(Qt::DayOfWeek day);
    /** Returns the calendar chosen for a new event. */
    [[nodiscard]] Akonadi::Collection chosenCalendar() const;

    /**
     * Your identities as names and addresses, the default one first, and all
     * your @p emails: an event you organize can invite people, with you as
     * its organizer; one someone else organizes only shows who is invited.
     */
    void setYou(const KCalendarCore::Person::List &identities, const QStringList &emails);
    /** The calendar an existing event is in, which decides how invitations are passed on. */
    void setCalendar(const Akonadi::Collection &calendar);
    /** Replaces the question asked before saving a change to who is invited; it returns whether to save. */
    void setAsk(const std::function<bool(const Invitations::Question &)> &ask);

    /** Saves, after asking when the change invites people or stops inviting them. */
    void accept() override;

    /** Returns a new event on @p day: an hour from the next whole hour when @p day is today, else 09:00. */
    [[nodiscard]] static KCalendarCore::Event::Ptr newEvent(QDate day, const QDateTime &now);

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void updateState();
    void allDayChanged(bool allDay);
    /** Lists the reminders for a timed or all-day event in every reminder box, keeping the chosen ones where they are offered. */
    void fillReminders(bool allDay);
    void fillReminder(QComboBox *box, bool allDay, int chosen, bool first);
    /** Adds a reminder box set to @p offset, with a button that removes it. */
    QComboBox *addReminder(int offset);
    void updateRepeat();
    /** The repeat rule as entered, or nothing while the current one is kept. */
    [[nodiscard]] std::optional<RepeatRule::Rule> enteredRule() const;
    void orderDays();
    /** The people typed in the invite box, or nothing when it holds something other than addresses. */
    [[nodiscard]] std::optional<KCalendarCore::Person::List> typedPeople() const;
    /** Invites the people typed in the invite box; returns false when it holds something other than addresses. */
    bool inviteTyped();
    void fillInvited();
    [[nodiscard]] bool askQuestion(const Invitations::Question &question);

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
    QFormLayout *mForm = nullptr;
    QVBoxLayout *mReminderLayout = nullptr;
    QList<QComboBox *> mReminders;
    QPushButton *mAddReminder = nullptr;
    /** The event's reminders as they were, or nothing when the dialog cannot show them. */
    std::optional<QList<int>> mOriginalReminders;
    QComboBox *mRepeat = nullptr;
    QSpinBox *mInterval = nullptr;
    QWidget *mDaysRow = nullptr;
    QHBoxLayout *mDaysLayout = nullptr;
    QList<QCheckBox *> mDays;
    QWidget *mEndRow = nullptr;
    QComboBox *mRepeatEnd = nullptr;
    QDateEdit *mUntil = nullptr;
    QSpinBox *mCount = nullptr;
    /** The event's repeat rule as it was, or nothing when the dialog cannot show it. */
    std::optional<RepeatRule::Rule> mOriginalRule;
    Qt::DayOfWeek mWeekStart = Qt::Monday;
    qint64 mLengthSeconds = 0;
    /** The start and end as first shown, to tell whether the user changed them. */
    QDateTime mShownStart;
    QDateTime mShownEnd;
    bool mAdjusting = false;
    /** Who the event invites as entered, keeping the answers of those already invited. */
    KCalendarCore::Attendee::List mAttendees;
    KCalendarCore::Person::List mIdentities;
    QStringList mEmails;
    Akonadi::Collection mSavedIn;
    std::function<bool(const Invitations::Question &)> mAsk;
    QWidget *mInviteRow = nullptr;
    QLineEdit *mInvite = nullptr;
    QPushButton *mAddInvite = nullptr;
    QListWidget *mInvited = nullptr;
    QPushButton *mRemoveInvite = nullptr;
    QLabel *mOrganizer = nullptr;
};
} // namespace KMail
