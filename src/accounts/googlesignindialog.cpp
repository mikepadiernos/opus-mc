/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "googlesignindialog.h"
#include "googleaccountsetup.h"
#include "googlemailsignin.h"

#include <Akonadi/AgentInstance>

#include <KLocalizedString>

#include <QDialogButtonBox>
#include <QIcon>
#include <QLabel>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
GoogleSignInDialog::GoogleSignInDialog(const QString &address, bool renew, GoogleMailSignIn *signIn, QWidget *parent)
    : QDialog(parent)
    , mAddress(address)
    , mRenew(renew)
    , mSignIn(signIn)
    , mStatus(new QLabel(this))
    , mProgress(new QProgressBar(this))
{
    mSignIn->setParent(this);
    setWindowTitle(i18nc("@title:window", "Sign In to Gmail"));
    auto layout = new QVBoxLayout(this);
    auto intro = new QLabel(i18nc("@info %1 is an address",
                                  "Google asks you to sign in for mail in your browser. Choose %1 there and allow access to your mail, then come back "
                                  "here. Reading and sending mail both use this sign-in.",
                                  mAddress),
                            this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    mStatus->setObjectName(u"signInStatus"_s);
    mStatus->setWordWrap(true);
    mStatus->hide();
    layout->addWidget(mStatus);
    mProgress->setObjectName(u"signInProgress"_s);
    mProgress->setRange(0, 0);
    mProgress->setTextVisible(false);
    mProgress->setAccessibleName(i18nc("@info:progress", "Waiting for Google"));
    mProgress->hide();
    layout->addWidget(mProgress);
    layout->addStretch();

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
    mOpen = buttons->addButton(i18nc("@action:button", "Open Sign-In Page"), QDialogButtonBox::ActionRole);
    mOpen->setObjectName(u"openSignInPage"_s);
    mOpen->setIcon(QIcon::fromTheme(u"internet-services-symbolic"_s));
    mOpen->setDefault(true);
    connect(mOpen, &QPushButton::clicked, this, &GoogleSignInDialog::openPage);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);

    connect(mSignIn, &GoogleMailSignIn::pageOpened, this, &GoogleSignInDialog::showWaiting);
    connect(mSignIn, &GoogleMailSignIn::failed, this, &GoogleSignInDialog::showFailure);
    connect(mSignIn, &GoogleMailSignIn::signedIn, this, [this](const QString &signedInAs) {
        mSignedInAddress = signedInAs;
        accept();
    });
    resize(460, layout->totalHeightForWidth(460));
}

QString GoogleSignInDialog::signIn(const QString &address, bool renew, QWidget *parent)
{
    QPointer<GoogleSignInDialog> dialog = new GoogleSignInDialog(address, renew, new GoogleMailSignIn, parent);
    const QString signedInAs = dialog->exec() == QDialog::Accepted && dialog ? dialog->signedInAddress() : QString();
    delete dialog;
    return signedInAs;
}

bool GoogleSignInDialog::signInAgain(const Akonadi::AgentInstance &instance, QWidget *parent)
{
    const QString address = GoogleAccountSetup::mailAddress(instance);
    if (address.isEmpty()) {
        return false;
    }
    if (!signIn(address, true, parent).isEmpty()) {
        // Reconfiguring is not enough: a resource that waits for a sign-in of its own keeps waiting for it.
        instance.restart();
    }
    return true;
}

QString GoogleSignInDialog::signedInAddress() const
{
    return mSignedInAddress;
}

void GoogleSignInDialog::openPage()
{
    if (mWaiting) {
        mSignIn->openPageAgain();
        return;
    }
    // One request at a time; the button returns once the page is open or it failed.
    mOpen->setEnabled(false);
    mStatus->hide();
    mSignIn->start(mAddress, mRenew);
}

void GoogleSignInDialog::showWaiting()
{
    mWaiting = true;
    mStatus->setText(i18nc("@info", "Waiting for you to finish in the browser. The page may have opened in a tab behind other windows."));
    mStatus->show();
    mProgress->show();
    mOpen->setText(i18nc("@action:button", "Open Page Again"));
    mOpen->setEnabled(true);
    growToFit();
}

void GoogleSignInDialog::showFailure(const QString &message)
{
    mWaiting = false;
    mStatus->setText(message);
    mStatus->show();
    mProgress->hide();
    mOpen->setText(i18nc("@action:button", "Try Again"));
    mOpen->setEnabled(true);
    growToFit();
}

void GoogleSignInDialog::growToFit()
{
    layout()->activate();
    resize(width(), std::max(height(), layout()->totalHeightForWidth(width())));
}
} // namespace KMail

#include "moc_googlesignindialog.cpp"
