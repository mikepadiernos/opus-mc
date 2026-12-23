/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "taskeditdialog.h"

#include <KLocalizedString>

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
    const QString notes = mNotes->toPlainText();
    const QString current = mTodo->descriptionIsRich() ? QTextDocumentFragment::fromHtml(mTodo->description()).toPlainText() : mTodo->description();
    if (notes != current) {
        edited->setDescription(notes, false);
    }
    return edited;
}
} // namespace KMail

#include "moc_taskeditdialog.cpp"
