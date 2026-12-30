/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>

namespace Akonadi
{
class AgentInstance;
}

namespace KMail
{
class AccountSyncTracker;

/**
 * Feeds an AccountSyncTracker from Akonadi's agent manager: every account's
 * state, progress, and errors, from startup, whether or not the Accounts
 * window is open. Agents that are not accounts, such as the mail filter, are
 * left out. It reads only local state and starts no sync.
 */
class AccountSyncMonitor : public QObject
{
    Q_OBJECT
public:
    explicit AccountSyncMonitor(AccountSyncTracker *tracker, QObject *parent = nullptr);
    ~AccountSyncMonitor() override;

private:
    void update(const Akonadi::AgentInstance &instance);

    AccountSyncTracker *const mTracker;
};
} // namespace KMail
