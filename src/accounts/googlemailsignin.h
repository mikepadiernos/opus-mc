/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QString>
#include <QUrl>

namespace KGAPI2
{
class AccountPromise;
}

namespace KMail
{
/**
 * Signs in to Gmail through the browser (#506) and saves the sign-in where
 * KDE's IMAP resource and Gmail transports of this profile look for it, so they
 * connect without opening a page of their own.
 */
class GoogleMailSignIn : public QObject
{
    Q_OBJECT
public:
    explicit GoogleMailSignIn(QObject *parent = nullptr);

    /**
     * Signs in as @p address. A saved sign-in is used as it is, unless
     * @p renew, which drops it first: Google may have revoked it, which only
     * signing in again repairs. While an earlier attempt still waits for
     * Google, its page is opened again instead.
     */
    virtual void start(const QString &address, bool renew);
    /** Opens the page the current attempt waits for again. */
    virtual void openPageAgain();

    /** Returns whether @p url is the first page of a Google sign-in. */
    [[nodiscard]] static bool isSignInPage(const QUrl &url);

Q_SIGNALS:
    /** Google's page was handed to the browser; it now waits for the user. */
    void pageOpened();
    /** The sign-in of @p address, as Google spells it, is saved. */
    void signedIn(const QString &address);
    void failed(const QString &message);

private Q_SLOTS:
    /** Receives the web pages this application opens while a sign-in starts. */
    void openUrl(const QUrl &url);

private:
    void request();
    void finish(KGAPI2::AccountPromise *promise);

    QString mAddress;
};
} // namespace KMail
