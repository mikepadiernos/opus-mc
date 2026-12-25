/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KCalendarCore/Todo>

#include <QDialog>

#include <optional>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

namespace KMail
{
/**
 * Edits a task's title, due date, priority, tags and reminder (#343), and
 * notes (#303). The changes go
 * into a copy of the task, which the Tasks workspace saves through Akonadi.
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

private:
    const KCalendarCore::Todo::Ptr mTodo;
    QLineEdit *const mTitle;
    QCheckBox *const mHasDue;
    QDateEdit *const mDue;
    QComboBox *const mPriority;
    QPlainTextEdit *const mNotes;
    QPushButton *mSave = nullptr;
    QLineEdit *mTags = nullptr;
    QComboBox *mReminder = nullptr;
    /** The task's reminder as it was, or nothing when the dialog cannot show it. */
    std::optional<int> mOriginalReminder;
};
} // namespace KMail
