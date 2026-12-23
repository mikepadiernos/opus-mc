/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "operationtracker.h"

#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/DispatcherInterface>
#include <Libkdepim/ProgressManager>

#include <KLocalizedString>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** The agent a progress item belongs to: KMail names agent jobs after the agent's identifier. */
QString accountOf(const KPIM::ProgressItem *item)
{
    const QString id = item->id();
    if (id == QLatin1StringView(OperationTracker::senderId)) {
        return Akonadi::DispatcherInterface().dispatcherInstance().identifier();
    }
    if (const QString agent = item->property("AgentIdentifier").toString(); !agent.isEmpty()) {
        return agent;
    }
    return Akonadi::AgentManager::self()->instance(id).isValid() ? id : QString();
}

int percentOf(const KPIM::ProgressItem *item)
{
    return item->progress() > 0 ? int(item->progress()) : -1;
}
}

OperationTracker::OperationTracker(OperationLog *log, QObject *parent)
    : QObject(parent)
    , mLog(log)
{
    auto progress = KPIM::ProgressManager::instance();
    connect(progress, &KPIM::ProgressManager::progressItemAdded, this, [this](KPIM::ProgressItem *item) {
        if (item->parent()) {
            return;
        }
        const QString account = accountOf(item);
        mLog->started(item->id(), item->label(), account, kindOf(item->id(), account), QDateTime::currentDateTimeUtc());
        mLog->progressed(item->id(), percentOf(item), item->status());
    });
    connect(progress, &KPIM::ProgressManager::progressItemProgress, this, [this](KPIM::ProgressItem *item, unsigned int) {
        if (!item->parent()) {
            mLog->progressed(item->id(), percentOf(item), {});
        }
    });
    connect(progress, &KPIM::ProgressManager::progressItemStatus, this, [this](KPIM::ProgressItem *item, const QString &status) {
        if (!item->parent()) {
            mLog->progressed(item->id(), percentOf(item), status);
        }
    });
    connect(progress, &KPIM::ProgressManager::progressItemCompleted, this, [this](KPIM::ProgressItem *item) {
        if (!item->parent()) {
            mLog->finished(item->id(), QDateTime::currentDateTimeUtc());
        }
    });
    connect(progress, &KPIM::ProgressManager::progressItemCanceled, this, [this](KPIM::ProgressItem *item) {
        if (!item->parent()) {
            mLog->canceled(item->id(), QDateTime::currentDateTimeUtc());
        }
    });
    connect(Akonadi::AgentManager::self(), &Akonadi::AgentManager::instanceError, this, [this](const Akonadi::AgentInstance &instance, const QString &message) {
        mLog->failed(instance.identifier(), instance.name(), message, QDateTime::currentDateTimeUtc());
    });
}

OperationTracker::~OperationTracker() = default;

Operation::Kind OperationTracker::kindOf(const QString &id, const QString &account)
{
    if (id == QLatin1StringView(senderId)) {
        return Operation::Kind::Send;
    }
    if (account == QLatin1StringView(mailFilterAgent)) {
        return Operation::Kind::Rule;
    }
    return account.isEmpty() ? Operation::Kind::Other : Operation::Kind::Sync;
}
} // namespace KMail

#include "moc_operationtracker.cpp"
