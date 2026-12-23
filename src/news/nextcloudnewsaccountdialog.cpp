/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "nextcloudnewsaccountdialog.h"
#include "nextcloudnewsclient.h"

#include <KLocalizedString>

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
NextcloudNewsAccountDialog::NextcloudNewsAccountDialog(QWidget *parent, const QUrl &server, const QString &user)
    : QDialog(parent)
    , mEditing(server.isValid())
    , mServer(new QLineEdit(this))
    , mUser(new QLineEdit(this))
    , mPassword(new QLineEdit(this))
    , mProblem(new QLabel(this))
{
    setWindowTitle(mEditing ? i18nc("@title:window", "Nextcloud News Account") : i18nc("@title:window", "Add a Nextcloud News Account"));
    auto layout = new QVBoxLayout(this);
    auto intro = new QLabel(i18nc("@info",
                                  "Sync News with the News app of your Nextcloud. Create an app password in Nextcloud under Personal settings › Security; "
                                  "it is kept in the system keychain. After the first sync, the account's feeds and articles stay available offline."),
                            this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto form = new QFormLayout;
    mServer->setObjectName(u"nextcloudServer"_s);
    mServer->setPlaceholderText(i18nc("@info:placeholder", "https://cloud.example.com"));
    mServer->setText(server.toString());
    mUser->setObjectName(u"nextcloudUser"_s);
    mUser->setText(user);
    mPassword->setObjectName(u"nextcloudAppPassword"_s);
    mPassword->setEchoMode(QLineEdit::Password);
    if (mEditing) {
        mPassword->setPlaceholderText(i18nc("@info:placeholder", "Leave empty to keep the current one"));
    }
    form->addRow(i18nc("@label:textbox", "&Server:"), mServer);
    form->addRow(i18nc("@label:textbox", "&User name:"), mUser);
    form->addRow(i18nc("@label:textbox", "&App password:"), mPassword);
    layout->addLayout(form);

    mProblem->setObjectName(u"nextcloudProblem"_s);
    mProblem->setWordWrap(true);
    layout->addWidget(mProblem);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mAccept = buttons->button(QDialogButtonBox::Ok);
    mAccept->setText(mEditing ? i18nc("@action:button", "Save") : i18nc("@action:button", "Add Account"));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    for (QLineEdit *edit : {mServer, mUser, mPassword}) {
        connect(edit, &QLineEdit::textChanged, this, &NextcloudNewsAccountDialog::updateState);
    }
    updateState();
}

NextcloudNewsAccountDialog::~NextcloudNewsAccountDialog() = default;

QUrl NextcloudNewsAccountDialog::server() const
{
    return serverUrl(mServer->text());
}

QString NextcloudNewsAccountDialog::user() const
{
    return mUser->text().trimmed();
}

QString NextcloudNewsAccountDialog::appPassword() const
{
    return mPassword->text();
}

QUrl NextcloudNewsAccountDialog::serverUrl(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    return QUrl(trimmed.contains(u"://"_s) ? trimmed : u"https://"_s + trimmed);
}

QString NextcloudNewsAccountDialog::problem(const QString &server, const QString &user, const QString &password, bool editing)
{
    const QUrl url = serverUrl(server);
    if (url.isEmpty()) {
        return i18nc("@info", "Enter the address of your Nextcloud.");
    }
    if (!url.isValid() || url.host().isEmpty()) {
        return i18nc("@info", "This is not a server address.");
    }
    if (!OpusMC::NextcloudNews::Client::isSecure(url)) {
        return i18nc("@info", "Use an https address, so the app password is never sent unencrypted.");
    }
    if (user.trimmed().isEmpty()) {
        return i18nc("@info", "Enter your Nextcloud user name.");
    }
    if (password.isEmpty() && !editing) {
        return i18nc("@info", "Enter an app password.");
    }
    return {};
}

void NextcloudNewsAccountDialog::updateState()
{
    const QString why = problem(mServer->text(), mUser->text(), mPassword->text(), mEditing);
    mProblem->setText(why);
    mProblem->setVisible(!why.isEmpty());
    mAccept->setEnabled(why.isEmpty());
}
} // namespace KMail

#include "moc_nextcloudnewsaccountdialog.cpp"
