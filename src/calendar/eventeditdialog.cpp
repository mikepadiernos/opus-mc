/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "eventeditdialog.h"
#include "eventreminders.h"

#include <KLocalizedString>

#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTextDocumentFragment>
#include <QTimeZone>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
QDateTime inSystemZone(const QDateTime &time)
{
    return time.toTimeZone(QTimeZone::systemTimeZone());
}

/** The reminder choice that leaves reminders the dialog cannot show as they are. */
constexpr int keepReminders = EventReminders::none + 1;

QString plain(const QString &text, bool rich)
{
    return rich ? QTextDocumentFragment::fromHtml(text).toPlainText() : text;
}
}

EventEditDialog::EventEditDialog(const KCalendarCore::Event::Ptr &event,
                                 bool isNew,
                                 const Akonadi::Collection::List &calendars,
                                 Akonadi::Collection::Id preferred,
                                 QWidget *parent)
    : QDialog(parent)
    , mEvent(event)
    , mCalendars(calendars)
    , mTitle(new QLineEdit(this))
    , mAllDay(new QCheckBox(i18nc("@option:check", "&All day"), this))
    , mStart(new QDateTimeEdit(this))
    , mEnd(new QDateTimeEdit(this))
    , mLocation(new QLineEdit(this))
    , mDescription(new QPlainTextEdit(this))
    , mCalendar(new QComboBox(this))
    , mProblem(new QLabel(this))
{
    setWindowTitle(isNew ? i18nc("@title:window", "New Event") : i18nc("@title:window", "Edit Event"));
    auto layout = new QVBoxLayout(this);
    if (event->recurs()) {
        auto note = new QLabel(i18nc("@info", "This event repeats. Changes apply to every time it happens."), this);
        note->setWordWrap(true);
        layout->addWidget(note);
    }

    auto form = new QFormLayout;
    mTitle->setObjectName(u"eventTitle"_s);
    mTitle->setText(event->summary());
    form->addRow(i18nc("@label:textbox", "&Title:"), mTitle);
    mAllDay->setObjectName(u"eventAllDay"_s);
    mAllDay->setChecked(event->allDay());
    form->addRow(QString(), mAllDay);
    mStart->setObjectName(u"eventStart"_s);
    mEnd->setObjectName(u"eventEnd"_s);
    for (QDateTimeEdit *edit : {mStart, mEnd}) {
        edit->setCalendarPopup(true);
        edit->setTimeZone(QTimeZone::systemTimeZone());
    }
    mStart->setDateTime(inSystemZone(event->dtStart()));
    mEnd->setDateTime(inSystemZone(event->hasEndDate() ? event->dtEnd() : event->dtStart()));
    form->addRow(i18nc("@label", "&Starts:"), mStart);
    form->addRow(i18nc("@label", "&Ends:"), mEnd);
    mLocation->setObjectName(u"eventLocation"_s);
    mLocation->setText(plain(event->location(), event->locationIsRich()));
    form->addRow(i18nc("@label:textbox", "&Where:"), mLocation);
    mReminder = new QComboBox(this);
    mReminder->setObjectName(u"eventReminder"_s);
    mOriginalReminder = EventReminders::offsetOf(event);
    fillReminders(event->allDay());
    mReminder->setCurrentIndex(std::max(0, mReminder->findData(mOriginalReminder.value_or(keepReminders))));
    form->addRow(i18nc("@label:listbox", "&Reminder:"), mReminder);
    mCalendar->setObjectName(u"eventCalendar"_s);
    for (const Akonadi::Collection &calendar : calendars) {
        mCalendar->addItem(calendar.displayName(), calendar.id());
    }
    if (const int index = mCalendar->findData(preferred); index >= 0) {
        mCalendar->setCurrentIndex(index);
    }
    if (isNew) {
        form->addRow(i18nc("@label:listbox", "&Calendar:"), mCalendar);
    } else {
        mCalendar->hide();
    }
    layout->addLayout(form);
    mDescription->setObjectName(u"eventDescription"_s);
    mDescription->setPlainText(plain(event->description(), event->descriptionIsRich()));
    mDescription->setPlaceholderText(i18nc("@info:placeholder", "Description"));
    layout->addWidget(mDescription, 1);
    mProblem->setObjectName(u"eventProblem"_s);
    mProblem->setWordWrap(true);
    layout->addWidget(mProblem);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    mSave = buttons->button(QDialogButtonBox::Save);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(mAllDay, &QCheckBox::toggled, this, &EventEditDialog::allDayChanged);
    // Moving the start moves the end with it, keeping the length.
    mLengthSeconds = std::max<qint64>(0, mStart->dateTime().secsTo(mEnd->dateTime()));
    connect(mStart, &QDateTimeEdit::dateTimeChanged, this, [this](const QDateTime &start) {
        mAdjusting = true;
        mEnd->setDateTime(start.addSecs(mLengthSeconds));
        mAdjusting = false;
        updateState();
    });
    connect(mEnd, &QDateTimeEdit::dateTimeChanged, this, [this](const QDateTime &end) {
        if (!mAdjusting && end >= mStart->dateTime()) {
            mLengthSeconds = mStart->dateTime().secsTo(end);
        }
        updateState();
    });
    connect(mCalendar, &QComboBox::currentIndexChanged, this, &EventEditDialog::updateState);
    allDayChanged(mAllDay->isChecked());
    mTitle->setFocus(Qt::OtherFocusReason);
}

EventEditDialog::~EventEditDialog() = default;

KCalendarCore::Event::Ptr EventEditDialog::newEvent(QDate day, const QDateTime &now)
{
    KCalendarCore::Event::Ptr event(new KCalendarCore::Event);
    const QTimeZone zone = QTimeZone::systemTimeZone();
    const QDateTime local = inSystemZone(now);
    QDateTime start;
    if (day == local.date() && local.time().hour() < 23) {
        start = QDateTime(day, QTime(local.time().hour() + 1, 0), zone);
    } else {
        start = QDateTime(day, QTime(9, 0), zone);
    }
    event->setDtStart(start);
    event->setDtEnd(start.addSecs(3600));
    return event;
}

void EventEditDialog::allDayChanged(bool allDay)
{
    const QString format = allDay ? QLocale().dateFormat(QLocale::ShortFormat) : QLocale().dateTimeFormat(QLocale::ShortFormat);
    for (QDateTimeEdit *edit : {mStart, mEnd}) {
        edit->setDisplayFormat(format);
    }
    fillReminders(allDay);
    updateState();
}

void EventEditDialog::fillReminders(bool allDay)
{
    const bool hadChoice = mReminder->count() > 0;
    const int previous = hadChoice ? mReminder->currentData().toInt() : EventReminders::none;
    const QSignalBlocker blocker(mReminder);
    mReminder->clear();
    const QList<EventReminders::Choice> choices = EventReminders::choices(allDay);
    for (const EventReminders::Choice &choice : choices) {
        mReminder->addItem(choice.label, choice.offset);
    }
    // The event's own reminder, when it is at another time or cannot be shown.
    if (!mOriginalReminder) {
        mReminder->addItem(i18nc("@item reminder", "Keep the current reminders"), keepReminders);
    } else if (mReminder->findData(*mOriginalReminder) < 0) {
        mReminder->addItem(EventReminders::describe(*mOriginalReminder, allDay), *mOriginalReminder);
    }
    int index = mReminder->findData(previous);
    if (index < 0) {
        // The timed and all-day reminders differ; take the first of the other kind.
        index = previous == EventReminders::none ? 0 : 1;
    }
    mReminder->setCurrentIndex(index);
}

void EventEditDialog::updateState()
{
    QString problem;
    if (mAllDay->isChecked() ? mEnd->date() < mStart->date() : mEnd->dateTime() < mStart->dateTime()) {
        problem = i18nc("@info", "The event ends before it starts.");
    } else if (!mCalendar->isHidden() && mCalendar->count() == 0) {
        problem = i18nc("@info", "No calendar takes new events; add a calendar account first.");
    }
    mProblem->setText(problem);
    mProblem->setVisible(!problem.isEmpty());
    mSave->setEnabled(problem.isEmpty());
}

KCalendarCore::Event::Ptr EventEditDialog::editedEvent() const
{
    KCalendarCore::Event::Ptr edited(mEvent->clone());
    edited->setSummary(mTitle->text().trimmed());
    const bool allDay = mAllDay->isChecked();
    if (allDay) {
        edited->setDtStart(mStart->date().startOfDay());
        // All-day ends are the last day itself.
        edited->setDtEnd(mEnd->date().startOfDay());
        edited->setAllDay(true);
    } else {
        edited->setAllDay(false);
        edited->setDtStart(mStart->dateTime());
        edited->setDtEnd(mEnd->dateTime());
    }
    if (mLocation->text() != plain(mEvent->location(), mEvent->locationIsRich())) {
        edited->setLocation(mLocation->text(), false);
    }
    if (mDescription->toPlainText() != plain(mEvent->description(), mEvent->descriptionIsRich())) {
        edited->setDescription(mDescription->toPlainText(), false);
    }
    // An unchanged reminder is left as it is, with whatever else it carries.
    if (const int reminder = mReminder->currentData().toInt(); reminder != keepReminders && (!mOriginalReminder || reminder != *mOriginalReminder)) {
        EventReminders::setOffset(edited, reminder);
    }
    return edited;
}

void EventEditDialog::setFirstDayOfWeek(Qt::DayOfWeek day)
{
    for (QDateTimeEdit *edit : {mStart, mEnd}) {
        if (QCalendarWidget *calendar = edit->calendarWidget()) {
            calendar->setFirstDayOfWeek(day);
        }
    }
}

Akonadi::Collection EventEditDialog::chosenCalendar() const
{
    const Akonadi::Collection::Id id = mCalendar->currentData().toLongLong();
    for (const Akonadi::Collection &calendar : mCalendars) {
        if (calendar.id() == id) {
            return calendar;
        }
    }
    return {};
}
} // namespace KMail

#include "moc_eventeditdialog.cpp"
