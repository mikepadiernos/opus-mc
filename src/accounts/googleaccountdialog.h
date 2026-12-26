/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "googleaccountsetup.h"

#include <QDialog>

#include <functional>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

namespace KMail
{
/**
 * Asks for a Google address and what to use from it (#500). Services the
 * address already has an account for, or whose resource is not installed, are
 * shown but cannot be chosen. Nothing is created until the Accounts window
 * takes the result.
 */
class GoogleAccountDialog : public QDialog
{
    Q_OBJECT
public:
    /** Returns the services that already have an account for an address. */
    using ExistingServices = std::function<QSet<GoogleAccountSetup::Service>(const QString &address)>;

    explicit GoogleAccountDialog(const QSet<GoogleAccountSetup::Service> &installed, ExistingServices existing, QWidget *parent = nullptr);

    /** Returns the full address entered, or an empty string while it is not one. */
    [[nodiscard]] QString address() const;
    [[nodiscard]] QSet<GoogleAccountSetup::Service> chosenServices() const;

private:
    void updateServices();
    void updateButtons();

    const QSet<GoogleAccountSetup::Service> mInstalled;
    const ExistingServices mExisting;
    QLineEdit *const mAddress;
    QCheckBox *const mMail;
    QCheckBox *const mGroupware;
    QLabel *const mStatus;
    QPushButton *mAdd = nullptr;
};
} // namespace KMail
