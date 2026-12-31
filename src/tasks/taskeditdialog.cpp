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
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextDocumentFragment>
#include <QTimeEdit>
#include <QTimeZone>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
constexpr int minutesPerDay = 24 * 60;
/** The reminder item that leaves reminders the dialog cannot show as they are. */
constexpr int keepReminders = EventReminders::none + 1;

/** An all-day task's reminder, a day and a time of day, as the same days before a due time. */
int timedOffset(int offset)
{
    const int days = offset >= 0 ? offset / minutesPerDay : -((-offset + minutesPerDay - 1) / minutesPerDay);
    return days * minutesPerDay;
}

/** A reminder before a due time as 09:00 on the same day, or on as many whole days before. */
int allDayOffset(int offset)
{
    const int days = offset >= 0 ? offset / minutesPerDay : -(-offset / minutesPerDay);
    return days * minutesPerDay + 9 * 60;
}
}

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
    // A due time is shown here, as the list shows it.
    const bool timed = todo->hasDueDate() && !todo->allDay();
    const QDateTime due = timed ? todo->dtDue().toTimeZone(QTimeZone::systemTimeZone()) : todo->dtDue();
    mDue->setDate(todo->hasDueDate() ? due.date() : QDate::currentDate());
    mHasTime = new QCheckBox(i18nc("@option:check a task's due time", "T&ime:"), this);
    mHasTime->setObjectName(u"taskHasTime"_s);
    mHasTime->setChecked(timed);
    mHasTime->setToolTip(i18nc("@info:tooltip", "Without a time, the task is due all day"));
    mTime = new QTimeEdit(this);
    mTime->setObjectName(u"taskTime"_s);
    mTime->setDisplayFormat(QLocale().timeFormat(QLocale::ShortFormat));
    mTime->setTime(timed ? due.time() : QTime(9, 0));
    mTime->setAccessibleName(i18nc("@info:whatsthis", "Due time"));
    mShownDate = mDue->date();
    mShownTime = mTime->time();
    mShownTimed = timed;
    auto dueRow = new QHBoxLayout;
    dueRow->setContentsMargins({});
    dueRow->addWidget(mDue, 1);
    dueRow->addWidget(mHasTime);
    dueRow->addWidget(mTime);
    form->addRow(mHasDue, dueRow);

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

    // A reminder at a time before a due time; for a task due all day, on the due date or days before it, at 09:00.
    mReminder = new QComboBox(this);
    mReminder->setObjectName(u"taskReminder"_s);
    mOriginalReminder = EventReminders::offsetOf(todo);
    fillReminders(!timed, mOriginalReminder.value_or(keepReminders));
    mReminder->setToolTip(i18nc("@info:tooltip", "Reminders need a due date"));
    form->addRow(i18nc("@label:listbox", "&Reminder:"), mReminder);
    layout->addLayout(form);

    const auto updateDue = [this]() {
        const bool hasDue = mHasDue->isChecked();
        mDue->setEnabled(hasDue);
        mHasTime->setEnabled(hasDue);
        mTime->setEnabled(hasDue && mHasTime->isChecked());
        mReminder->setEnabled(hasDue);
    };
    updateDue();
    connect(mHasDue, &QCheckBox::toggled, this, updateDue);
    connect(mHasTime, &QCheckBox::toggled, this, updateDue);
    connect(mHasTime, &QCheckBox::toggled, this, &TaskEditDialog::timeToggled);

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

void TaskEditDialog::fillReminders(bool allDay, int selected)
{
    mReminder->clear();
    const QList<EventReminders::Choice> choices = EventReminders::choices(allDay);
    for (const EventReminders::Choice &choice : choices) {
        mReminder->addItem(describeReminder(choice.offset, allDay), choice.offset);
    }
    if (!mOriginalReminder) {
        mReminder->addItem(i18nc("@item reminder", "Keep the current reminders"), keepReminders);
    }
    if (mReminder->findData(selected) < 0 && selected != keepReminders) {
        mReminder->addItem(describeReminder(selected, allDay), selected);
    }
    mReminder->setCurrentIndex(std::max(0, mReminder->findData(selected)));
}

QString TaskEditDialog::describeReminder(int offset, bool allDay)
{
    // A task has a due time, not a start.
    if (!allDay && offset == 0) {
        return i18nc("@item reminder", "At the due time");
    }
    return EventReminders::describe(offset, allDay);
}

void TaskEditDialog::timeToggled(bool timed)
{
    int selected = mReminder->currentData().toInt();
    if (selected != EventReminders::none && selected != keepReminders) {
        selected = timed ? timedOffset(selected) : allDayOffset(selected);
    }
    fillReminders(!timed, selected);
}

bool TaskEditDialog::dueUnchanged() const
{
    return mTodo->hasDueDate() && mHasDue->isChecked() && mDue->date() == mShownDate && mHasTime->isChecked() == mShownTimed
        && (!mShownTimed || mTime->time() == mShownTime);
}

KCalendarCore::Todo::Ptr TaskEditDialog::editedTodo() const
{
    KCalendarCore::Todo::Ptr edited(mTodo->clone());
    edited->setSummary(mTitle->text().trimmed());
    if (!mHasDue->isChecked()) {
        edited->setDtDue(QDateTime(), true);
    } else if (!dueUnchanged()) {
        if (mHasTime->isChecked()) {
            // Entered as the time here, kept in the zone of a task that had a time.
            const QDateTime entered(mDue->date(), mTime->time(), QTimeZone::systemTimeZone());
            const bool hadTime = mTodo->hasDueDate() && !mTodo->allDay();
            edited->setDtDue(hadTime ? entered.toTimeZone(mTodo->dtDue().timeZone()) : entered, true);
            edited->setAllDay(false);
        } else {
            // A due date without a time, like a deadline day.
            edited->setDtDue(mDue->date().startOfDay(), true);
            edited->setAllDay(true);
        }
    }
    edited->setPriority(mPriority->currentData().toInt());
    if (const QStringList tags = tagsFromText(mTags->text()); tags != mTodo->categories()) {
        edited->setCategories(tags);
    }
    // Without a due date there is nothing to remind of; otherwise an unchanged reminder is left as it is.
    if (!mHasDue->isChecked()) {
        if (mOriginalReminder.value_or(keepReminders) != EventReminders::none) {
            edited->clearAlarms();
        }
    } else if (const int reminder = mReminder->currentData().toInt(); reminder != keepReminders && (!mOriginalReminder || reminder != *mOriginalReminder)) {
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
