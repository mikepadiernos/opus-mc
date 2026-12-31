/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Todo>

#include <QDateTime>
#include <QDialog>

#include <optional>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTimeEdit;

namespace KMail
{
/**
 * Edits a task's title, due date, priority, tags and reminder (#343), and
 * notes (#303). The changes go
 * into a copy of the task, which the Tasks workspace saves through Akonadi.
 * A due date can have a time (#603); without one the task is due all day.
 * The due date and time are left as they were unless they are changed.
 */
class TaskEditDialog : public QDialog
{
    Q_OBJECT
public:
    explicit TaskEditDialog(const KCalendarCore::Todo::Ptr &todo, QWidget *parent = nullptr);
    ~TaskEditDialog() override;

    /** Returns a copy of the task with the entered values. */
    [[nodiscard]] KCalendarCore::Todo::Ptr editedTodo() const;

    /** Starts the due date picker's weeks on @p day (#372); by default the locale's. */
    void setFirstDayOfWeek(Qt::DayOfWeek day);

    /** The priorities offered: none (0), high (1), medium (5), and low (9), as iCalendar numbers them. */
    [[nodiscard]] static QList<int> priorities();

    /** Splits tags typed as "home, errands" into the words, without empty ones or repeats. */
    [[nodiscard]] static QStringList tagsFromText(const QString &text);

    /** Describes a task's reminder at @p offset from its due date, or from its due time unless @p allDay. */
    [[nodiscard]] static QString describeReminder(int offset, bool allDay);

private:
    /** Offers the reminders for an all-day or a timed due date, choosing @p selected. */
    void fillReminders(bool allDay, int selected);
    /** Changes the reminder chosen to match a due date that gained or lost its time. */
    void timeToggled(bool timed);
    /** Whether the due date and time are as the task had them. */
    [[nodiscard]] bool dueUnchanged() const;

    const KCalendarCore::Todo::Ptr mTodo;
    QLineEdit *const mTitle;
    QCheckBox *const mHasDue;
    QDateEdit *const mDue;
    QComboBox *const mPriority;
    QPlainTextEdit *const mNotes;
    QPushButton *mSave = nullptr;
    QLineEdit *mTags = nullptr;
    QComboBox *mReminder = nullptr;
    QCheckBox *mHasTime = nullptr;
    QTimeEdit *mTime = nullptr;
    /** The task's reminder as it was, or nothing when the dialog cannot show it. */
    std::optional<int> mOriginalReminder;
    /** The due date and time as first shown. */
    QDate mShownDate;
    QTime mShownTime;
    bool mShownTimed = false;
};
} // namespace KMail
