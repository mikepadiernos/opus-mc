/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "googlemailsignin.h"
#include "googleaccountsetup.h"

#include <KGAPI/Account>
#include <KGAPI/AccountManager>

#include <KLocalizedString>

#include <QCoreApplication>
#include <QDesktopServices>
#include <QHash>

using namespace Qt::Literals::StringLiterals;
using KGAPI2::AccountManager;
using KGAPI2::AccountPromise;

namespace KMail
{
namespace
{
// The registration of KDE's IMAP resource and Gmail transport, which find the saved sign-in by it. It is public in their source code.
constexpr auto apiKey = "554041944266.apps.googleusercontent.com"_L1;
constexpr auto apiSecret = "mdT1DjzohxN3npUUzkENT0gO"_L1;

/** Returns the pages of sign-ins that still wait for Google, by address. LibKGAPI keeps one request per address and opens its page only once. */
QHash<QString, QUrl> &waitingPages()
{
    static QHash<QString, QUrl> pages;
    return pages;
}
} // namespace

GoogleMailSignIn::GoogleMailSignIn(QObject *parent)
    : QObject(parent)
{
}

bool GoogleMailSignIn::isSignInPage(const QUrl &url)
{
    return url.scheme() == "https"_L1 && url.host() == "accounts.google.com"_L1 && url.path().startsWith("/o/oauth2/"_L1);
}

void GoogleMailSignIn::start(const QString &address, bool renew)
{
    mAddress = address;
    if (!renew || waitingPages().contains(address)) {
        request();
        return;
    }
    // Finding it also opens the wallet, so removing it takes effect before the request.
    connect(AccountManager::instance()->findAccount(apiKey, address), &AccountPromise::finished, this, [this](AccountPromise *saved) {
        if (const KGAPI2::AccountPtr account = saved->account()) {
            AccountManager::instance()->removeScopes(apiKey, account->accountName(), account->scopes());
        }
        request();
    });
}

void GoogleMailSignIn::request()
{
    AccountPromise *promise = AccountManager::instance()->getAccount(apiKey, apiSecret, mAddress, {KGAPI2::Account::mailScopeUrl()});
    connect(promise, &AccountPromise::finished, this, &GoogleMailSignIn::finish);
    if (waitingPages().contains(mAddress)) {
        openPageAgain();
        return;
    }
    // LibKGAPI opens the page itself and does not tell its address, which opening it again needs.
    QDesktopServices::setUrlHandler(u"https"_s, this, "openUrl");
    // Outlives this object, as the request does.
    connect(promise, &AccountPromise::finished, QCoreApplication::instance(), [address = mAddress]() {
        waitingPages().remove(address);
    });
}

void GoogleMailSignIn::openUrl(const QUrl &url)
{
    QDesktopServices::unsetUrlHandler(u"https"_s);
    if (!isSignInPage(url)) {
        QDesktopServices::openUrl(url);
        QDesktopServices::setUrlHandler(u"https"_s, this, "openUrl");
        return;
    }
    waitingPages().insert(mAddress, url);
    openPageAgain();
}

void GoogleMailSignIn::openPageAgain()
{
    const QUrl page = waitingPages().value(mAddress);
    if (page.isEmpty()) {
        return;
    }
    if (QDesktopServices::openUrl(page)) {
        Q_EMIT pageOpened();
    } else {
        Q_EMIT failed(i18nc("@info", "The browser could not be opened."));
    }
}

void GoogleMailSignIn::finish(AccountPromise *promise)
{
    QDesktopServices::unsetUrlHandler(u"https"_s);
    const KGAPI2::AccountPtr account = promise->account();
    if (promise->hasError() || !account) {
        Q_EMIT failed(i18nc("@info",
                            "The sign-in was not completed. Check that this computer is online and that its password wallet is open, then try again and allow "
                            "access to your mail."));
        return;
    }
    const QString signedInAs = account->accountName();
    if (signedInAs.compare(mAddress, Qt::CaseInsensitive) == 0) {
        Q_EMIT signedIn(signedInAs);
        return;
    }
    // Another account was chosen in the browser. Its sign-in is kept only if it belongs to an account here.
    if (!GoogleAccountSetup::existingServices(signedInAs).contains(GoogleAccountSetup::Service::Mail)) {
        AccountManager::instance()->removeScopes(apiKey, signedInAs, account->scopes());
    }
    Q_EMIT failed(i18nc("@info", "You signed in as %1 instead of %2. Try again and choose %2.", signedInAs, mAddress));
}
} // namespace KMail

#include "moc_googlemailsignin.cpp"
