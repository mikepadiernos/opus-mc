/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "applicationactivation.h"
#include "opusmcdbus.h"

#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>

#include <utility>

using namespace OpusMC;

ApplicationActivation::ApplicationActivation(const QString &instance, const QDBusConnection &connection, QObject *parent)
    : QObject(parent)
    , mInstance(instance)
    , mConnection(connection)
{
}

ApplicationActivation::~ApplicationActivation()
{
    if (mRegistered) {
        mConnection.unregisterService(dbusServiceName(mInstance));
        mConnection.unregisterObject(QString::fromLatin1(activationPath));
    }
}

ApplicationActivation::StartResult ApplicationActivation::start(const QStringList &arguments, const QString &workingDirectory, const QString &activationToken)
{
    if (!mInstance.startsWith(QLatin1StringView("opus-mc-")) || mRegistered) {
        mError = QStringLiteral("Start Opus MC through its profile launcher");
        return StartResult::Failed;
    }
    if (!mConnection.isConnected() || !mConnection.registerObject(QString::fromLatin1(activationPath), this, QDBusConnection::ExportScriptableSlots)) {
        mError = QStringLiteral("Could not export Opus MC activation: ") + mConnection.lastError().message();
        return StartResult::Failed;
    }
    const auto service = dbusServiceName(mInstance);
    const auto reply = mConnection.interface()->registerService(service);
    if (reply.isValid() && reply.value() == QDBusConnectionInterface::ServiceRegistered) {
        mRegistered = true;
        Activate(arguments, workingDirectory, activationToken);
        return StartResult::PrimaryInstance;
    }
    mConnection.unregisterObject(QString::fromLatin1(activationPath));
    if (!reply.isValid()) {
        mError = QStringLiteral("Could not own Opus MC activation: ") + reply.error().message();
        return StartResult::Failed;
    }
    QDBusInterface owner(service, QString::fromLatin1(activationPath), QString::fromLatin1(activationInterface), mConnection);
    owner.setTimeout(5000);
    const QDBusReply<void> forwarded = owner.call(QStringLiteral("Activate"), arguments, workingDirectory, activationToken);
    if (!forwarded.isValid()) {
        mError = QStringLiteral("Could not activate the running Opus MC profile: ") + forwarded.error().message();
        return StartResult::Failed;
    }
    return StartResult::Forwarded;
}

void ApplicationActivation::setReady()
{
    if (mReady) {
        return;
    }
    while (!mPending.isEmpty()) {
        const auto pending = std::exchange(mPending, {});
        for (const auto &request : pending) {
            Q_EMIT activationRequested(request.arguments, request.workingDirectory, request.activationToken);
        }
    }
    mReady = true;
}

QString ApplicationActivation::errorString() const
{
    return mError;
}

void ApplicationActivation::Activate(const QStringList &arguments, const QString &workingDirectory, const QString &activationToken)
{
    if (mReady) {
        Q_EMIT activationRequested(arguments, workingDirectory, activationToken);
    } else {
        mPending.append({arguments, workingDirectory, activationToken});
    }
}
