/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "accountsyncmonitor.h"
#include "accountlistmodel.h"
#include "accountsync.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>

namespace KMail
{
namespace
{
bool isAccount(const Akonadi::AgentInstance &instance)
{
    return AccountListModel::isAccount(instance.type().capabilities(), instance.type().mimeTypes());
}

AccountSyncTracker::Status statusOf(const Akonadi::AgentInstance &instance)
{
    switch (instance.status()) {
    case Akonadi::AgentInstance::Running:
        return AccountSyncTracker::Status::Running;
    case Akonadi::AgentInstance::Broken:
        return AccountSyncTracker::Status::Broken;
    case Akonadi::AgentInstance::NotConfigured:
        return AccountSyncTracker::Status::NotConfigured;
    case Akonadi::AgentInstance::Idle:
        break;
    }
    return AccountSyncTracker::Status::Idle;
}
} // namespace

AccountSyncMonitor::AccountSyncMonitor(AccountSyncTracker *tracker, QObject *parent)
    : QObject(parent)
    , mTracker(tracker)
{
    auto manager = Akonadi::AgentManager::self();
    connect(manager, &Akonadi::AgentManager::instanceAdded, this, &AccountSyncMonitor::update);
    connect(manager, &Akonadi::AgentManager::instanceStatusChanged, this, &AccountSyncMonitor::update);
    connect(manager, &Akonadi::AgentManager::instanceProgressChanged, this, &AccountSyncMonitor::update);
    connect(manager, &Akonadi::AgentManager::instanceNameChanged, this, &AccountSyncMonitor::update);
    connect(manager, &Akonadi::AgentManager::instanceOnline, this, [this](const Akonadi::AgentInstance &instance) {
        update(instance);
    });
    connect(manager, &Akonadi::AgentManager::instanceError, this, [this](const Akonadi::AgentInstance &instance, const QString &message) {
        if (isAccount(instance)) {
            mTracker->reportError(instance.identifier(), instance.name(), message);
        }
    });
    connect(manager, &Akonadi::AgentManager::instanceRemoved, this, [this](const Akonadi::AgentInstance &instance) {
        mTracker->remove(instance.identifier());
    });
    const Akonadi::AgentInstance::List instances = manager->instances();
    for (const Akonadi::AgentInstance &instance : instances) {
        update(instance);
    }
}

AccountSyncMonitor::~AccountSyncMonitor() = default;

void AccountSyncMonitor::update(const Akonadi::AgentInstance &instance)
{
    if (!isAccount(instance)) {
        return;
    }
    mTracker->update(instance.identifier(), instance.name(), statusOf(instance), instance.statusMessage(), instance.progress(), instance.isOnline());
}
} // namespace KMail

#include "moc_accountsyncmonitor.cpp"
