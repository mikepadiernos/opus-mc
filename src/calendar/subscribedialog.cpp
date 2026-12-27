/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "subscribedialog.h"
#include "calendarsubscription.h"

#include <KLocalizedString>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
SubscribeDialog::SubscribeDialog(QWidget *parent)
    : QDialog(parent)
    , mAddress(new QLineEdit(this))
    , mName(new QLineEdit(this))
    , mPeriod(new QComboBox(this))
    , mHint(new QLabel(this))
{
    setObjectName(u"calendarSubscribeDialog"_s);
    setWindowTitle(i18nc("@title:window", "Subscribe to Calendar"));
    auto intro = new QLabel(i18nc("@info",
                                  "Paste the address of a published calendar, such as a webcal:// link or one ending in .ics. It is added as a "
                                  "calendar you can read but not change; its last copy stays on this computer for when you are offline."),
                            this);
    intro->setWordWrap(true);

    mAddress->setObjectName(u"subscribeAddress"_s);
    mAddress->setPlaceholderText(u"webcal://example.org/calendar.ics"_s);
    mAddress->setClearButtonEnabled(true);
    mName->setObjectName(u"subscribeName"_s);
    mPeriod->setObjectName(u"subscribePeriod"_s);
    mPeriod->addItem(i18nc("@item:inlistbox how often a calendar is fetched", "Every 15 minutes"), 15);
    mPeriod->addItem(i18nc("@item:inlistbox how often a calendar is fetched", "Every hour"), 60);
    mPeriod->addItem(i18nc("@item:inlistbox how often a calendar is fetched", "Every 6 hours"), 360);
    mPeriod->addItem(i18nc("@item:inlistbox how often a calendar is fetched", "Once a day"), 1440);
    mPeriod->setCurrentIndex(1);
    mHint->setObjectName(u"subscribeHint"_s);
    mHint->setWordWrap(true);

    auto form = new QFormLayout;
    form->addRow(i18nc("@label:textbox", "Address:"), mAddress);
    form->addRow(i18nc("@label:textbox", "Name:"), mName);
    form->addRow(i18nc("@label:listbox", "Update:"), mPeriod);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    mSubscribeButton = buttons->addButton(i18nc("@action:button", "Subscribe"), QDialogButtonBox::AcceptRole);
    mSubscribeButton->setObjectName(u"subscribeButton"_s);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    connect(mAddress, &QLineEdit::textChanged, this, &SubscribeDialog::update);
    connect(mName, &QLineEdit::textEdited, this, [this]() {
        mNameEdited = !mName->text().trimmed().isEmpty();
        update();
    });

    auto layout = new QVBoxLayout(this);
    layout->addWidget(intro);
    layout->addLayout(form);
    layout->addWidget(mHint);
    layout->addWidget(buttons);
    resize(520, sizeHint().height());
    update();
}

SubscribeDialog::~SubscribeDialog() = default;

void SubscribeDialog::setAddress(const QString &address)
{
    mAddress->setText(address);
}

QUrl SubscribeDialog::url() const
{
    return CalendarSubscription::normalized(mAddress->text());
}

QString SubscribeDialog::name() const
{
    const QString name = mName->text().simplified();
    return name.isEmpty() ? CalendarSubscription::suggestedName(url()) : name;
}

int SubscribeDialog::minutes() const
{
    return mPeriod->currentData().toInt();
}

void SubscribeDialog::update()
{
    const QUrl address = url();
    if (!mNameEdited) {
        mName->setText(address.isValid() ? CalendarSubscription::suggestedName(address) : QString());
    }
    const bool typed = !mAddress->text().trimmed().isEmpty();
    mHint->setText(typed && !address.isValid() ? i18nc("@info", "This is not a web address. It should start with webcal://, https://, or http://.")
                                               : QString());
    mHint->setVisible(!mHint->text().isEmpty());
    mSubscribeButton->setEnabled(address.isValid() && !name().isEmpty());
}
} // namespace KMail

#include "moc_subscribedialog.cpp"
