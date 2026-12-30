/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "eventeditdialog.h"
#include "eventreminders.h"

#include <KEmailAddress>
#include <KGuiItem>
#include <KLocalizedString>
#include <KMessageBox>

#include <QCalendarWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDateTimeEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTextDocumentFragment>
#include <QTimeZone>
#include <QToolButton>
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
/** The repeat choice that leaves a rule the dialog cannot show as it is. */
constexpr int keepRule = -1;
/** A new reminder starts here: a quarter of an hour before, or the morning of an all-day event. */
constexpr int firstExtraReminder = -15;
constexpr int firstExtraAllDayReminder = 9 * 60;

QString plain(const QString &text, bool rich)
{
    return rich ? QTextDocumentFragment::fromHtml(text).toPlainText() : text;
}

bool isInvited(const KCalendarCore::Attendee::List &attendees, const QString &email)
{
    return std::any_of(attendees.cbegin(), attendees.cend(), [&email](const KCalendarCore::Attendee &attendee) {
        return attendee.email().compare(email, Qt::CaseInsensitive) == 0;
    });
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
    if (event->allDay()) {
        // Dates, shown as they are rather than moved to another day by the time zone.
        mStart->setDateTime(event->dtStart().date().startOfDay(QTimeZone::systemTimeZone()));
        mEnd->setDateTime((event->hasEndDate() ? event->dtEnd() : event->dtStart()).date().startOfDay(QTimeZone::systemTimeZone()));
    } else {
        mStart->setDateTime(inSystemZone(event->dtStart()));
        mEnd->setDateTime(inSystemZone(event->hasEndDate() ? event->dtEnd() : event->dtStart()));
    }
    form->addRow(i18nc("@label", "&Starts:"), mStart);
    form->addRow(i18nc("@label", "&Ends:"), mEnd);
    mLocation->setObjectName(u"eventLocation"_s);
    mLocation->setText(plain(event->location(), event->locationIsRich()));
    form->addRow(i18nc("@label:textbox", "&Where:"), mLocation);
    mForm = form;

    // Repeat rule (#454).
    mOriginalRule = RepeatRule::read(event);
    mRepeat = new QComboBox(this);
    mRepeat->setObjectName(u"eventRepeat"_s);
    mRepeat->addItem(i18nc("@item repeat", "Does not repeat"), int(RepeatRule::Frequency::None));
    mRepeat->addItem(i18nc("@item repeat", "Daily"), int(RepeatRule::Frequency::Daily));
    mRepeat->addItem(i18nc("@item repeat", "Weekly"), int(RepeatRule::Frequency::Weekly));
    mRepeat->addItem(i18nc("@item repeat", "Monthly"), int(RepeatRule::Frequency::Monthly));
    mRepeat->addItem(i18nc("@item repeat", "Yearly"), int(RepeatRule::Frequency::Yearly));
    if (!mOriginalRule) {
        mRepeat->addItem(i18nc("@item repeat", "Keep the current repeat rule"), keepRule);
    }
    form->addRow(i18nc("@label:listbox", "Re&peat:"), mRepeat);
    mInterval = new QSpinBox(this);
    mInterval->setObjectName(u"eventRepeatEvery"_s);
    mInterval->setRange(1, 99);
    form->addRow(i18nc("@label:spinbox repeat every so many days or weeks", "E&very:"), mInterval);
    mDaysRow = new QWidget(this);
    mDaysLayout = new QHBoxLayout(mDaysRow);
    mDaysLayout->setContentsMargins({});
    for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
        auto box = new QCheckBox(QLocale().dayName(day, QLocale::ShortFormat), mDaysRow);
        box->setObjectName(u"eventRepeatDay"_s + QString::number(day));
        box->setAccessibleName(QLocale().dayName(day));
        mDays.append(box);
    }
    orderDays();
    form->addRow(i18nc("@label repeat on these days", "On:"), mDaysRow);
    mEndRow = new QWidget(this);
    auto endLayout = new QHBoxLayout(mEndRow);
    endLayout->setContentsMargins({});
    mRepeatEnd = new QComboBox(mEndRow);
    mRepeatEnd->setObjectName(u"eventRepeatEnd"_s);
    mRepeatEnd->addItem(i18nc("@item repeat ends", "Never"), int(RepeatRule::End::Never));
    mRepeatEnd->addItem(i18nc("@item repeat ends", "On"), int(RepeatRule::End::OnDate));
    mRepeatEnd->addItem(i18nc("@item repeat ends", "After"), int(RepeatRule::End::AfterCount));
    mUntil = new QDateEdit(mEndRow);
    mUntil->setObjectName(u"eventRepeatUntil"_s);
    mUntil->setCalendarPopup(true);
    mCount = new QSpinBox(mEndRow);
    mCount->setObjectName(u"eventRepeatCount"_s);
    mCount->setRange(1, 999);
    mCount->setSuffix(i18nc("@item:valuesuffix a number of times", " times"));
    endLayout->addWidget(mRepeatEnd);
    endLayout->addWidget(mUntil);
    endLayout->addWidget(mCount);
    endLayout->addStretch(1);
    form->addRow(i18nc("@label:listbox the repeat ends", "Repeat e&nds:"), mEndRow);
    {
        const RepeatRule::Rule rule = mOriginalRule.value_or(RepeatRule::Rule{});
        mRepeat->setCurrentIndex(std::max(0, mRepeat->findData(mOriginalRule ? int(rule.frequency) : keepRule)));
        mInterval->setValue(rule.interval);
        const QDate start = mStart->date();
        const QList<Qt::DayOfWeek> days = rule.days.isEmpty() ? QList<Qt::DayOfWeek>{static_cast<Qt::DayOfWeek>(start.dayOfWeek())} : rule.days;
        for (const Qt::DayOfWeek day : days) {
            mDays.at(day - 1)->setChecked(true);
        }
        mRepeatEnd->setCurrentIndex(std::max(0, mRepeatEnd->findData(int(rule.end))));
        mUntil->setDate(rule.until.isValid() ? rule.until : start.addMonths(1));
        mCount->setValue(rule.count > 0 ? rule.count : 10);
    }

    // Reminders (#334, #454).
    mOriginalReminders = EventReminders::offsetsOf(event);
    auto reminderBox = new QWidget(this);
    mReminderLayout = new QVBoxLayout(reminderBox);
    mReminderLayout->setContentsMargins({});
    if (!mOriginalReminders) {
        addReminder(keepReminders);
    } else if (mOriginalReminders->isEmpty()) {
        addReminder(EventReminders::none);
    } else {
        for (const int offset : std::as_const(*mOriginalReminders)) {
            addReminder(offset);
        }
    }
    mAddReminder = new QPushButton(QIcon::fromTheme(u"list-add-symbolic"_s), i18nc("@action:button", "Add Reminder"), reminderBox);
    mAddReminder->setObjectName(u"eventAddReminder"_s);
    connect(mAddReminder, &QPushButton::clicked, this, [this]() {
        QComboBox *box = addReminder(mAllDay->isChecked() ? firstExtraAllDayReminder : firstExtraReminder);
        box->setFocus(Qt::OtherFocusReason);
        updateState();
    });
    auto addRow = new QHBoxLayout;
    addRow->addWidget(mAddReminder);
    addRow->addStretch(1);
    mReminderLayout->addLayout(addRow);
    form->addRow(i18nc("@label:listbox", "&Reminders:"), reminderBox);

    // Who is invited (#454).
    mAttendees = event->attendees();
    auto inviteBox = new QWidget(this);
    auto inviteLayout = new QVBoxLayout(inviteBox);
    inviteLayout->setContentsMargins({});
    mInviteRow = new QWidget(inviteBox);
    auto inviteRow = new QHBoxLayout(mInviteRow);
    inviteRow->setContentsMargins({});
    mInvite = new QLineEdit(mInviteRow);
    mInvite->setObjectName(u"eventInvite"_s);
    mInvite->setPlaceholderText(i18nc("@info:placeholder", "Name <address>, or an address"));
    mInvite->setClearButtonEnabled(true);
    // Return invites the people typed rather than saving the event.
    mInvite->installEventFilter(this);
    mAddInvite = new QPushButton(QIcon::fromTheme(u"list-add-user"_s), i18nc("@action:button", "Invite"), mInviteRow);
    mAddInvite->setObjectName(u"eventAddInvite"_s);
    mAddInvite->setAutoDefault(false);
    inviteRow->addWidget(mInvite, 1);
    inviteRow->addWidget(mAddInvite);
    inviteLayout->addWidget(mInviteRow);
    mInvited = new QListWidget(inviteBox);
    mInvited->setObjectName(u"eventInvited"_s);
    mInvited->setAccessibleName(i18nc("@label the people an event invites", "Invited"));
    mInvited->setSelectionMode(QAbstractItemView::ExtendedSelection);
    mInvited->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    inviteLayout->addWidget(mInvited);
    mRemoveInvite = new QPushButton(QIcon::fromTheme(u"list-remove-user"_s), i18nc("@action:button", "Remove"), inviteBox);
    mRemoveInvite->setObjectName(u"eventRemoveInvite"_s);
    mRemoveInvite->setAutoDefault(false);
    mRemoveInvite->setEnabled(false);
    auto removeRow = new QHBoxLayout;
    removeRow->addWidget(mRemoveInvite);
    removeRow->addStretch(1);
    inviteLayout->addLayout(removeRow);
    mOrganizer = new QLabel(inviteBox);
    mOrganizer->setObjectName(u"eventOrganizer"_s);
    mOrganizer->setWordWrap(true);
    inviteLayout->addWidget(mOrganizer);
    form->addRow(i18nc("@label:textbox", "&Invite:"), inviteBox);
    if (auto label = qobject_cast<QLabel *>(form->labelForField(inviteBox))) {
        label->setBuddy(mInvite);
    }
    connect(mInvite, &QLineEdit::textChanged, this, &EventEditDialog::updateState);
    connect(mAddInvite, &QPushButton::clicked, this, [this]() {
        inviteTyped();
        mInvite->setFocus(Qt::OtherFocusReason);
    });
    connect(mInvited, &QListWidget::itemSelectionChanged, this, [this]() {
        mRemoveInvite->setEnabled(!mInvited->selectedItems().isEmpty());
    });
    connect(mRemoveInvite, &QPushButton::clicked, this, [this]() {
        const QList<QListWidgetItem *> selected = mInvited->selectedItems();
        for (const QListWidgetItem *item : selected) {
            const QString email = item->data(Qt::UserRole).toString();
            mAttendees.removeIf([&email](const KCalendarCore::Attendee &attendee) {
                return attendee.email().compare(email, Qt::CaseInsensitive) == 0;
            });
        }
        fillInvited();
        updateState();
    });
    fillInvited();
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
    connect(mRepeat, &QComboBox::currentIndexChanged, this, &EventEditDialog::updateRepeat);
    connect(mRepeatEnd, &QComboBox::currentIndexChanged, this, &EventEditDialog::updateRepeat);
    connect(mInterval, &QSpinBox::valueChanged, this, &EventEditDialog::updateRepeat);
    connect(mUntil, &QDateEdit::dateChanged, this, &EventEditDialog::updateState);
    updateRepeat();
    allDayChanged(mAllDay->isChecked());
    mShownStart = mStart->dateTime();
    mShownEnd = mEnd->dateTime();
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
    for (int i = 0; i < mReminders.size(); ++i) {
        QComboBox *box = mReminders.at(i);
        fillReminder(box, allDay, box->currentData().toInt(), i == 0);
    }
}

void EventEditDialog::fillReminder(QComboBox *box, bool allDay, int chosen, bool first)
{
    const QSignalBlocker blocker(box);
    box->clear();
    const QList<EventReminders::Choice> choices = EventReminders::choices(allDay);
    for (const EventReminders::Choice &choice : choices) {
        box->addItem(choice.label, choice.offset);
    }
    // The event's own reminders, when they are at other times or cannot be shown.
    if (!mOriginalReminders) {
        if (first) {
            box->addItem(i18nc("@item reminder", "Keep the current reminders"), keepReminders);
        }
    } else {
        for (const int offset : std::as_const(*mOriginalReminders)) {
            if (box->findData(offset) < 0) {
                box->addItem(EventReminders::describe(offset, allDay), offset);
            }
        }
    }
    int index = box->findData(chosen);
    if (index < 0) {
        // The timed and all-day reminders differ; take the first of the other kind.
        index = chosen == EventReminders::none ? 0 : 1;
    }
    box->setCurrentIndex(index);
}

QComboBox *EventEditDialog::addReminder(int offset)
{
    const bool first = mReminders.isEmpty();
    auto box = new QComboBox(this);
    box->setObjectName(first ? u"eventReminder"_s : u"eventReminder"_s + QString::number(mReminders.size() + 1));
    fillReminder(box, mAllDay->isChecked(), offset, first);
    auto row = new QHBoxLayout;
    row->addWidget(box, 1);
    if (!first) {
        auto remove = new QToolButton(this);
        remove->setObjectName(u"eventRemoveReminder"_s);
        remove->setIcon(QIcon::fromTheme(u"list-remove-symbolic"_s));
        remove->setText(i18nc("@action:button", "Remove Reminder"));
        remove->setToolTip(remove->text());
        row->addWidget(remove);
        connect(remove, &QToolButton::clicked, this, [this, box, remove, row]() {
            mReminders.removeOne(box);
            mReminderLayout->removeItem(row);
            box->deleteLater();
            remove->deleteLater();
            row->deleteLater();
            updateState();
        });
    }
    connect(box, &QComboBox::currentIndexChanged, this, &EventEditDialog::updateState);
    // Above the Add Reminder button.
    mReminderLayout->insertLayout(static_cast<int>(mReminders.size()), row);
    mReminders.append(box);
    return box;
}

void EventEditDialog::orderDays()
{
    for (QCheckBox *box : std::as_const(mDays)) {
        mDaysLayout->removeWidget(box);
    }
    for (int i = 0; i < 7; ++i) {
        mDaysLayout->addWidget(mDays.at((mWeekStart - 1 + i) % 7));
    }
}

void EventEditDialog::updateRepeat()
{
    const int frequency = mRepeat->currentData().toInt();
    const bool repeats = frequency != int(RepeatRule::Frequency::None) && frequency != keepRule;
    mForm->setRowVisible(mInterval, repeats);
    mForm->setRowVisible(mDaysRow, frequency == int(RepeatRule::Frequency::Weekly));
    mForm->setRowVisible(mEndRow, repeats);
    const int n = mInterval->value();
    switch (static_cast<RepeatRule::Frequency>(frequency)) {
    case RepeatRule::Frequency::Daily:
        mInterval->setSuffix(i18ncp("@item:valuesuffix every so many days", " day", " days", n));
        break;
    case RepeatRule::Frequency::Weekly:
        mInterval->setSuffix(i18ncp("@item:valuesuffix every so many weeks", " week", " weeks", n));
        break;
    case RepeatRule::Frequency::Monthly:
        mInterval->setSuffix(i18ncp("@item:valuesuffix every so many months", " month", " months", n));
        break;
    case RepeatRule::Frequency::Yearly:
        mInterval->setSuffix(i18ncp("@item:valuesuffix every so many years", " year", " years", n));
        break;
    case RepeatRule::Frequency::None:
        break;
    }
    const auto end = static_cast<RepeatRule::End>(mRepeatEnd->currentData().toInt());
    mUntil->setVisible(end == RepeatRule::End::OnDate);
    mCount->setVisible(end == RepeatRule::End::AfterCount);
    updateState();
}

std::optional<RepeatRule::Rule> EventEditDialog::enteredRule() const
{
    const int frequency = mRepeat->currentData().toInt();
    if (frequency == keepRule) {
        return std::nullopt;
    }
    RepeatRule::Rule rule;
    rule.frequency = static_cast<RepeatRule::Frequency>(frequency);
    if (rule.frequency == RepeatRule::Frequency::None) {
        return rule;
    }
    rule.interval = mInterval->value();
    if (rule.frequency == RepeatRule::Frequency::Weekly) {
        for (int day = Qt::Monday; day <= Qt::Sunday; ++day) {
            if (mDays.at(day - 1)->isChecked()) {
                rule.days.append(static_cast<Qt::DayOfWeek>(day));
            }
        }
    }
    rule.end = static_cast<RepeatRule::End>(mRepeatEnd->currentData().toInt());
    if (rule.end == RepeatRule::End::OnDate) {
        rule.until = mUntil->date();
    } else if (rule.end == RepeatRule::End::AfterCount) {
        rule.count = mCount->value();
    }
    return rule;
}

void EventEditDialog::updateState()
{
    QString problem;
    if (mAllDay->isChecked() ? mEnd->date() < mStart->date() : mEnd->dateTime() < mStart->dateTime()) {
        problem = i18nc("@info", "The event ends before it starts.");
    } else if (!mCalendar->isHidden() && mCalendar->count() == 0) {
        problem = i18nc("@info", "No calendar takes new events; add a calendar account first.");
    } else if (const auto rule = enteredRule();
               rule && rule->frequency != RepeatRule::Frequency::None && rule->end == RepeatRule::End::OnDate && rule->until < mStart->date()) {
        problem = i18nc("@info", "The repeat ends before the event starts.");
    } else if (mInvite && !typedPeople()) {
        problem = i18nc("@info", "Enter the people to invite by address, such as ada@example.org, or Ada Lovelace <ada@example.org>.");
    }
    if (mAddInvite) {
        const auto typed = typedPeople();
        mAddInvite->setEnabled(typed && !typed->isEmpty());
    }
    if (mAddReminder) {
        // Reminders the dialog cannot show are kept or replaced as a whole.
        mAddReminder->setEnabled(!mReminders.isEmpty() && mReminders.constFirst()->currentData().toInt() != keepReminders);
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
    // Times the user left alone stay as they are: in the event's own zone, floating, or dates.
    const bool kindChanged = allDay != mEvent->allDay();
    const bool startChanged = kindChanged || (allDay ? mStart->date() != mShownStart.date() : mStart->dateTime() != mShownStart);
    const bool endChanged = kindChanged || (allDay ? mEnd->date() != mShownEnd.date() : mEnd->dateTime() != mShownEnd);
    const QDateTime originalEnd = mEvent->hasEndDate() ? mEvent->dtEnd() : mEvent->dtStart();
    if (allDay) {
        // Dates in the event's own representation; a timed event made all-day takes floating dates.
        const QTimeZone startZone = kindChanged ? QTimeZone(QTimeZone::LocalTime) : mEvent->dtStart().timeRepresentation();
        const QTimeZone endZone = kindChanged ? QTimeZone(QTimeZone::LocalTime) : originalEnd.timeRepresentation();
        if (startChanged) {
            edited->setDtStart(mStart->date().startOfDay(startZone));
        }
        if (endChanged) {
            // All-day ends are the last day itself.
            edited->setDtEnd(mEnd->date().startOfDay(endZone));
        }
        edited->setAllDay(true);
    } else {
        edited->setAllDay(false);
        // The fields show the system zone; changed times go back into the event's own zone,
        // as moves in the hour grid do (EventTiming::retimed). An all-day event made timed
        // takes the system zone, as a new event does.
        const QTimeZone startZone = kindChanged ? QTimeZone::systemTimeZone() : mEvent->dtStart().timeRepresentation();
        const QTimeZone endZone = kindChanged ? QTimeZone::systemTimeZone() : originalEnd.timeRepresentation();
        if (startChanged) {
            edited->setDtStart(mStart->dateTime().toTimeZone(startZone));
        }
        if (endChanged) {
            edited->setDtEnd(mEnd->dateTime().toTimeZone(endZone));
        }
    }
    if (mLocation->text() != plain(mEvent->location(), mEvent->locationIsRich())) {
        edited->setLocation(mLocation->text(), false);
    }
    if (mDescription->toPlainText() != plain(mEvent->description(), mEvent->descriptionIsRich())) {
        edited->setDescription(mDescription->toPlainText(), false);
    }
    // An unchanged rule is left as it is.
    if (const std::optional<RepeatRule::Rule> rule = enteredRule(); rule && (!mOriginalRule || *rule != *mOriginalRule)) {
        RepeatRule::apply(edited, *rule, mWeekStart);
    }
    // Unchanged reminders are left as they are, with whatever else they carry.
    if (!mReminders.isEmpty() && mReminders.constFirst()->currentData().toInt() != keepReminders) {
        QList<int> offsets;
        for (const QComboBox *box : std::as_const(mReminders)) {
            const int offset = box->currentData().toInt();
            if (offset != EventReminders::none && !offsets.contains(offset)) {
                offsets.append(offset);
            }
        }
        std::sort(offsets.begin(), offsets.end());
        if (!mOriginalReminders || offsets != *mOriginalReminders) {
            EventReminders::setOffsets(edited, offsets);
        }
    }
    // Those still invited keep their answers; you organize an event that invites people.
    if (!Invitations::changes(mEvent->attendees(), mAttendees).isEmpty()) {
        edited->setAttendees(mAttendees);
        if (!mAttendees.isEmpty()) {
            if (const KCalendarCore::Person organizer = Invitations::organizerFor(mEvent, mIdentities); !organizer.isEmpty()) {
                edited->setOrganizer(organizer);
            }
        }
    }
    return edited;
}

std::optional<KCalendarCore::Person::List> EventEditDialog::typedPeople() const
{
    KCalendarCore::Person::List people;
    const QStringList entries = KEmailAddress::splitAddressList(mInvite->text().trimmed());
    for (const QString &entry : entries) {
        if (entry.trimmed().isEmpty()) {
            continue;
        }
        const KCalendarCore::Person person = KCalendarCore::Person::fromFullName(entry.trimmed());
        if (!KCalendarCore::Person::isValidEmail(person.email())) {
            return std::nullopt;
        }
        people.append(person);
    }
    return people;
}

bool EventEditDialog::inviteTyped()
{
    const std::optional<KCalendarCore::Person::List> people = typedPeople();
    if (!people) {
        return false;
    }
    if (people->isEmpty()) {
        return true;
    }
    const KCalendarCore::Attendee::List original = mEvent->attendees();
    for (const KCalendarCore::Person &person : *people) {
        if (isInvited(mAttendees, person.email())) {
            continue;
        }
        // Someone removed and invited again keeps their answer.
        const auto was = std::find_if(original.cbegin(), original.cend(), [&person](const KCalendarCore::Attendee &attendee) {
            return attendee.email().compare(person.email(), Qt::CaseInsensitive) == 0;
        });
        if (was != original.cend()) {
            mAttendees.append(*was);
        } else {
            mAttendees.append(
                KCalendarCore::Attendee(person.name(), person.email(), true, KCalendarCore::Attendee::NeedsAction, KCalendarCore::Attendee::ReqParticipant));
        }
    }
    mInvite->clear();
    fillInvited();
    updateState();
    return true;
}

void EventEditDialog::fillInvited()
{
    mInvited->clear();
    const KCalendarCore::Attendee::List original = mEvent->attendees();
    for (const KCalendarCore::Attendee &attendee : std::as_const(mAttendees)) {
        const QString person = KCalendarCore::Person(attendee.name(), attendee.email()).fullName();
        const QString answer =
            isInvited(original, attendee.email()) ? Invitations::answerName(attendee.status()) : i18nc("@item someone just invited, not saved yet", "New");
        auto item = new QListWidgetItem(i18nc("@item %1 is a person and their address, %2 their answer", "%1 (%2)", person, answer), mInvited);
        item->setData(Qt::UserRole, attendee.email());
    }
    // Only the organizer changes who is invited.
    const bool yours = Invitations::organizedByYou(mEvent, mEmails);
    mInviteRow->setVisible(yours);
    mInvited->setVisible(!mAttendees.isEmpty());
    mRemoveInvite->setVisible(yours && !mAttendees.isEmpty());
    mRemoveInvite->setEnabled(false);
    QString organizer;
    if (!yours) {
        organizer = i18nc("@info %1 is a person", "Organized by %1, who decides who is invited.", Invitations::who(mEvent->organizer()));
    } else if (!mAttendees.isEmpty()) {
        if (const KCalendarCore::Person you = Invitations::organizerFor(mEvent, mIdentities); !you.isEmpty()) {
            organizer = i18nc("@info %1 is your name and address", "Invitations come from %1.", you.fullName());
        }
    }
    mOrganizer->setText(organizer);
    mOrganizer->setVisible(!organizer.isEmpty());
}

void EventEditDialog::setYou(const KCalendarCore::Person::List &identities, const QStringList &emails)
{
    mIdentities = identities;
    mEmails = emails;
    fillInvited();
    updateState();
}

void EventEditDialog::setCalendar(const Akonadi::Collection &calendar)
{
    mSavedIn = calendar;
}

void EventEditDialog::setAsk(const std::function<bool(const Invitations::Question &)> &ask)
{
    mAsk = ask;
}

bool EventEditDialog::askQuestion(const Invitations::Question &question)
{
    const QString text = u"<qt><p>"_s + question.text.toHtmlEscaped() + u"</p><p>"_s + question.detail.toHtmlEscaped() + u"</p></qt>"_s;
    return KMessageBox::questionTwoActions(this, text, i18nc("@title:window", "Invite People"), KGuiItem(question.confirm), KGuiItem(question.decline))
        == KMessageBox::PrimaryAction;
}

void EventEditDialog::accept()
{
    // People still in the invite box are invited too.
    if (!inviteTyped() || !mSave->isEnabled()) {
        return;
    }
    const Invitations::Changes changes = Invitations::changes(mEvent->attendees(), mAttendees);
    if (!changes.isEmpty()) {
        const QString resource = mCalendar->isHidden() ? mSavedIn.resource() : chosenCalendar().resource();
        const Invitations::Question question = Invitations::askBeforeSaving(changes, Invitations::deliveryFor(resource));
        // Not saving goes back to the event, so nothing is sent unasked.
        if (!(mAsk ? mAsk(question) : askQuestion(question))) {
            return;
        }
    }
    QDialog::accept();
}

bool EventEditDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == mInvite && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if ((key == Qt::Key_Return || key == Qt::Key_Enter) && !mInvite->text().trimmed().isEmpty()) {
            inviteTyped();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}

void EventEditDialog::setFirstDayOfWeek(Qt::DayOfWeek day)
{
    mWeekStart = day;
    orderDays();
    if (QCalendarWidget *calendar = mUntil->calendarWidget()) {
        calendar->setFirstDayOfWeek(day);
    }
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
