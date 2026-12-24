/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "taskeditdialog.h"
#include "../calendar/eventreminders.h"

#include <KLocalizedString>

#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextDocumentFragment>
#include <QTimeZone>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
TaskEditDialog::TaskEditDialog(const KCalendarCore::Todo::Ptr &todo, QWidget *parent)
    : QDialog(parent)
    , mTodo(todo)
    , mTitle(new QLineEdit(this))
    , mHasDue(new QCheckBox(i18nc("@option:check", "&Due:"), this))
    , mDue(new QDateEdit(this))
    , mPriority(new QComboBox(this))
    , mNotes(new QPlainTextEdit(this))
{
    setWindowTitle(i18nc("@title:window", "Edit Task"));
    auto layout = new QVBoxLayout(this);
    auto form = new QFormLayout;
    mTitle->setObjectName(u"taskTitle"_s);
    mTitle->setText(todo->summary());
    form->addRow(i18nc("@label:textbox", "&Title:"), mTitle);

    mHasDue->setObjectName(u"taskHasDue"_s);
    mDue->setObjectName(u"taskDue"_s);
    mDue->setCalendarPopup(true);
    mHasDue->setChecked(todo->hasDueDate());
    mDue->setDate(todo->hasDueDate() ? (todo->allDay() ? todo->dtDue().date() : todo->dtDue().toTimeZone(QTimeZone::systemTimeZone()).date())
                                     : QDate::currentDate());
    mDue->setEnabled(todo->hasDueDate());
    connect(mHasDue, &QCheckBox::toggled, mDue, &QWidget::setEnabled);
    form->addRow(mHasDue, mDue);

    mPriority->setObjectName(u"taskPriority"_s);
    const QStringList names{i18nc("@item:inlistbox task priority", "None"),
                            i18nc("@item:inlistbox task priority", "High"),
                            i18nc("@item:inlistbox task priority", "Medium"),
                            i18nc("@item:inlistbox task priority", "Low")};
    const QList<int> values = priorities();
    for (int i = 0; i < values.size(); ++i) {
        mPriority->addItem(names.at(i), values.at(i));
    }
    // Other priorities round to the nearest offered one.
    const int priority = todo->priority();
    mPriority->setCurrentIndex(priority == 0 ? 0 : priority <= 3 ? 1 : priority <= 6 ? 2 : 3);
    form->addRow(i18nc("@label:listbox", "&Priority:"), mPriority);

    mTags = new QLineEdit(this);
    mTags->setObjectName(u"taskTags"_s);
    mTags->setText(todo->categories().join(u", "_s));
    mTags->setPlaceholderText(i18nc("@info:placeholder", "home, errands"));
    mTags->setToolTip(i18nc("@info:tooltip", "Words that group tasks, separated by commas"));
    form->addRow(i18nc("@label:textbox", "Ta&gs:"), mTags);

    // A reminder on the due date, or days before it, at 09:00.
    mReminder = new QComboBox(this);
    mReminder->setObjectName(u"taskReminder"_s);
    const QList<EventReminders::Choice> choices = EventReminders::choices(true);
    for (const EventReminders::Choice &choice : choices) {
        mReminder->addItem(choice.label, choice.offset);
    }
    mOriginalReminder = EventReminders::offsetOf(todo);
    if (!mOriginalReminder) {
        mReminder->addItem(i18nc("@item reminder", "Keep the current reminders"), EventReminders::none + 1);
    } else if (mReminder->findData(*mOriginalReminder) < 0) {
        mReminder->addItem(EventReminders::describe(*mOriginalReminder, true), *mOriginalReminder);
    }
    mReminder->setCurrentIndex(std::max(0, mReminder->findData(mOriginalReminder.value_or(EventReminders::none + 1))));
    mReminder->setEnabled(todo->hasDueDate());
    mReminder->setToolTip(i18nc("@info:tooltip", "Reminders need a due date"));
    connect(mHasDue, &QCheckBox::toggled, mReminder, &QWidget::setEnabled);
    form->addRow(i18nc("@label:listbox", "&Reminder:"), mReminder);
    layout->addLayout(form);

    mNotes->setObjectName(u"taskNotes"_s);
    mNotes->setPlainText(todo->descriptionIsRich() ? QTextDocumentFragment::fromHtml(todo->description()).toPlainText() : todo->description());
    mNotes->setPlaceholderText(i18nc("@info:placeholder", "Notes"));
    layout->addWidget(mNotes, 1);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    mSave = buttons->button(QDialogButtonBox::Save);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    connect(mTitle, &QLineEdit::textChanged, this, [this](const QString &text) {
        mSave->setEnabled(!text.trimmed().isEmpty());
    });
    mSave->setEnabled(!mTitle->text().trimmed().isEmpty());
}

TaskEditDialog::~TaskEditDialog() = default;

QList<int> TaskEditDialog::priorities()
{
    return {0, 1, 5, 9};
}

QStringList TaskEditDialog::tagsFromText(const QString &text)
{
    QStringList tags;
    const QStringList parts = text.split(u',');
    for (const QString &part : parts) {
        const QString tag = part.simplified();
        if (!tag.isEmpty() && !tags.contains(tag, Qt::CaseInsensitive)) {
            tags.append(tag);
        }
    }
    return tags;
}

void TaskEditDialog::setFirstDayOfWeek(Qt::DayOfWeek day)
{
    if (QCalendarWidget *calendar = mDue->calendarWidget()) {
        calendar->setFirstDayOfWeek(day);
    }
}

KCalendarCore::Todo::Ptr TaskEditDialog::editedTodo() const
{
    KCalendarCore::Todo::Ptr edited(mTodo->clone());
    edited->setSummary(mTitle->text().trimmed());
    if (mHasDue->isChecked()) {
        // A due date without a time, like a deadline day.
        edited->setDtDue(mDue->date().startOfDay(), true);
        edited->setAllDay(true);
    } else {
        edited->setDtDue(QDateTime(), true);
    }
    edited->setPriority(mPriority->currentData().toInt());
    if (const QStringList tags = tagsFromText(mTags->text()); tags != mTodo->categories()) {
        edited->setCategories(tags);
    }
    // Without a due date there is nothing to remind of; otherwise an unchanged reminder is left as it is.
    if (!mHasDue->isChecked()) {
        if (mOriginalReminder.value_or(EventReminders::none + 1) != EventReminders::none) {
            edited->clearAlarms();
        }
    } else if (const int reminder = mReminder->currentData().toInt();
               reminder != EventReminders::none + 1 && (!mOriginalReminder || reminder != *mOriginalReminder)) {
        EventReminders::setOffset(edited, reminder);
    }
    const QString notes = mNotes->toPlainText();
    const QString current = mTodo->descriptionIsRich() ? QTextDocumentFragment::fromHtml(mTodo->description()).toPlainText() : mTodo->description();
    if (notes != current) {
        edited->setDescription(notes, false);
    }
    return edited;
}
} // namespace KMail

#include "moc_taskeditdialog.cpp"
