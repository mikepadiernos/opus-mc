/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "googleaccountdialog.h"

#include <KLocalizedString>

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <tuple>
#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
using Service = GoogleAccountSetup::Service;

GoogleAccountDialog::GoogleAccountDialog(const QSet<Service> &installed, ExistingServices existing, QWidget *parent)
    : QDialog(parent)
    , mInstalled(installed)
    , mExisting(std::move(existing))
    , mAddress(new QLineEdit(this))
    , mMail(new QCheckBox(i18nc("@option:check", "&Mail"), this))
    , mGroupware(new QCheckBox(i18nc("@option:check", "&Calendars, contacts, and tasks"), this))
    , mStatus(new QLabel(this))
{
    setWindowTitle(i18nc("@title:window", "Add Google Account"));
    auto layout = new QVBoxLayout(this);
    auto intro = new QLabel(i18nc("@info",
                                  "Use your Gmail, Google calendars, contacts, and tasks here. Everything is kept on this computer as well, so it "
                                  "stays available offline. Google asks you to sign in once for mail and once for calendars, contacts, and tasks; "
                                  "for those, choose Configure… in the window that opens first."),
                            this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto form = new QFormLayout;
    mAddress->setObjectName(u"googleAddress"_s);
    mAddress->setPlaceholderText(i18nc("@info:placeholder", "name@gmail.com"));
    form->addRow(i18nc("@label:textbox", "&Address:"), mAddress);
    mMail->setObjectName(u"googleMail"_s);
    mGroupware->setObjectName(u"googleGroupware"_s);
    form->addRow(i18nc("@label", "Use for:"), mMail);
    form->addRow(QString(), mGroupware);
    layout->addLayout(form);
    mMail->setChecked(mInstalled.contains(Service::Mail));
    mGroupware->setChecked(mInstalled.contains(Service::Groupware));

    mStatus->setObjectName(u"googleStatus"_s);
    mStatus->setWordWrap(true);
    layout->addWidget(mStatus);
    layout->addStretch();

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mAdd = buttons->button(QDialogButtonBox::Ok);
    mAdd->setText(i18nc("@action:button", "Add Account"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(mAddress, &QLineEdit::textChanged, this, &GoogleAccountDialog::updateServices);
    connect(mMail, &QCheckBox::toggled, this, &GoogleAccountDialog::updateButtons);
    connect(mGroupware, &QCheckBox::toggled, this, &GoogleAccountDialog::updateButtons);
    updateServices();
    resize(460, sizeHint().height());
}

QString GoogleAccountDialog::address() const
{
    return GoogleAccountSetup::normalizedAddress(mAddress->text());
}

QSet<Service> GoogleAccountDialog::chosenServices() const
{
    QSet<Service> chosen;
    if (mMail->isEnabled() && mMail->isChecked()) {
        chosen.insert(Service::Mail);
    }
    if (mGroupware->isEnabled() && mGroupware->isChecked()) {
        chosen.insert(Service::Groupware);
    }
    return chosen;
}

void GoogleAccountDialog::updateServices()
{
    const QString entered = address();
    const QSet<Service> existing = entered.isEmpty() ? QSet<Service>() : mExisting(entered);
    QStringList notes;
    for (const auto &[box, service, name] : {std::tuple{mMail, Service::Mail, i18nc("@item a Google service", "Mail")},
                                             std::tuple{mGroupware, Service::Groupware, i18nc("@item Google services", "Calendars, contacts, and tasks")}}) {
        box->setEnabled(mInstalled.contains(service) && !existing.contains(service));
        if (!mInstalled.contains(service)) {
            notes.append(i18nc("@info %1 is a service", "%1: needs a part of Opus MC that is not installed.", name));
        } else if (existing.contains(service)) {
            notes.append(i18nc("@info %1 is a service", "%1: this address is already added.", name));
        }
    }
    mStatus->setText(notes.join(u'\n'));
    updateButtons();
}

void GoogleAccountDialog::updateButtons()
{
    mAdd->setEnabled(!address().isEmpty() && !chosenServices().isEmpty());
}
} // namespace KMail

#include "moc_googleaccountdialog.cpp"
