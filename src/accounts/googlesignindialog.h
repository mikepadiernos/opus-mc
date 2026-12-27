/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDialog>

class QLabel;
class QProgressBar;
class QPushButton;

namespace Akonadi
{
class AgentInstance;
}

namespace KMail
{
class GoogleMailSignIn;

/**
 * Guides one Gmail sign-in (#506): explains it, opens Google's page when asked,
 * shows that it waits, opens the page again, and reports what went wrong. It is
 * accepted once Google confirmed the sign-in.
 */
class GoogleSignInDialog : public QDialog
{
    Q_OBJECT
public:
    /** Signs in as @p address through @p signIn, which the dialog takes over. With @p renew, a saved sign-in is replaced. */
    GoogleSignInDialog(const QString &address, bool renew, GoogleMailSignIn *signIn, QWidget *parent = nullptr);

    /**
     * Asks the user to sign in as @p address, replacing a saved sign-in with
     * @p renew. Returns the address Google confirmed, or an empty string when
     * the user cancelled.
     */
    [[nodiscard]] static QString signIn(const QString &address, bool renew, QWidget *parent);
    /**
     * Replaces the sign-in of @p instance when it is a Gmail account, then
     * connects it again. Returns false, doing nothing, for any other account.
     */
    static bool signInAgain(const Akonadi::AgentInstance &instance, QWidget *parent);

    /** Returns the address Google confirmed, or an empty string before that. */
    [[nodiscard]] QString signedInAddress() const;

private:
    void openPage();
    void showWaiting();
    void showFailure(const QString &message);
    /** Makes room for wrapped text shown later, which a window does not do by itself. */
    void growToFit();

    const QString mAddress;
    const bool mRenew;
    GoogleMailSignIn *const mSignIn;
    QLabel *const mStatus;
    QProgressBar *const mProgress;
    QPushButton *mOpen = nullptr;
    QString mSignedInAddress;
    bool mWaiting = false;
};
} // namespace KMail
