/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "nextcloudsignin.h"

#include <QDialog>
#include <QHash>
#include <QSet>

#include <functional>

class QLabel;
class QLineEdit;
class QListWidget;
class QNetworkAccessManager;
class QPushButton;

namespace KMail
{
/**
 * Adds a Nextcloud account (#374): the server address, sign-in in the browser
 * with Login Flow v2, then every service the server offers, selected for the
 * user to confirm. Services Opus MC cannot sync yet are listed but cannot be
 * chosen. Nothing is created or stored until the Accounts window takes the
 * result.
 */
class NextcloudAccountDialog : public QDialog
{
    Q_OBJECT
public:
    explicit NextcloudAccountDialog(QWidget *parent = nullptr, QNetworkAccessManager *network = nullptr);
    ~NextcloudAccountDialog() override;

    [[nodiscard]] NextcloudSignIn::Credentials credentials() const;
    [[nodiscard]] QSet<NextcloudSignIn::Service> chosenServices() const;

    /**
     * Lists @p service as one this installation cannot set up, with @p note
     * saying why, such as a missing resource. Call before signing in.
     */
    void setUnavailable(NextcloudSignIn::Service service, const QString &note);

    /** For tests: what opens the sign-in page; by default the browser. */
    void setOpenUrl(std::function<void(const QUrl &)> openUrl);
    /** For tests: how often the sign-in is checked. */
    void setPollInterval(int milliseconds);

private:
    void signIn();
    void showServices(const NextcloudSignIn::ServerInfo &info);
    void updateButtons();
    void setStatus(const QString &text);

    QNetworkAccessManager *mNetwork = nullptr;
    NextcloudSignIn::LoginFlow *mFlow = nullptr;
    NextcloudSignIn::Credentials mCredentials;
    std::function<void(const QUrl &)> mOpenUrl;
    QHash<NextcloudSignIn::Service, QString> mUnavailable;
    QLineEdit *const mServer;
    QPushButton *const mSignIn;
    QLabel *const mStatus;
    QListWidget *const mServices;
    QPushButton *mAdd = nullptr;
};
} // namespace KMail
