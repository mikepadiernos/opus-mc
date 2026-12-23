/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDialog>
#include <QUrl>

class QLabel;
class QLineEdit;
class QPushButton;

namespace KMail
{
/**
 * Asks for a Nextcloud News account: the server address, user name, and an
 * app password (#297). The Accounts window hands them to the Nextcloud News
 * resource, which keeps the password in the system keychain. When editing an
 * account, an empty password keeps the stored one.
 */
class NextcloudNewsAccountDialog : public QDialog
{
    Q_OBJECT
public:
    /** For a new account; with @p server and @p user, to edit an existing one. */
    explicit NextcloudNewsAccountDialog(QWidget *parent = nullptr, const QUrl &server = {}, const QString &user = {});
    ~NextcloudNewsAccountDialog() override;

    [[nodiscard]] QUrl server() const;
    [[nodiscard]] QString user() const;
    [[nodiscard]] QString appPassword() const;

    /** Returns the address @p text names; one without a scheme is taken as https. */
    [[nodiscard]] static QUrl serverUrl(const QString &text);

    /** Returns why the entries cannot be used, or an empty string when they can. */
    [[nodiscard]] static QString problem(const QString &server, const QString &user, const QString &password, bool editing);

private:
    void updateState();

    const bool mEditing;
    QLineEdit *const mServer;
    QLineEdit *const mUser;
    QLineEdit *const mPassword;
    QLabel *const mProblem;
    QPushButton *mAccept = nullptr;
};
} // namespace KMail
