/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QStringList>

namespace OpusMC
{
class ApplicationActivation : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.mikepadiernos.opus_mc.Application")

public:
    enum class StartResult {
        PrimaryInstance,
        Forwarded,
        Failed,
    };

    /** Bind activation to one profile and bus; this does not change any profile settings. */
    explicit ApplicationActivation(const QString &instance, const QDBusConnection &connection, QObject *parent = nullptr);
    ~ApplicationActivation() override;

    /** Own the profile service or forward the full invocation to its owner; failures set errorString(). */
    [[nodiscard]] StartResult start(const QStringList &arguments, const QString &workingDirectory, const QString &activationToken);

    /** Deliver every queued invocation in order once the application kernel is ready. */
    void setReady();

    /** Describe the most recent startup or forwarding failure, without throwing. */
    [[nodiscard]] QString errorString() const;

public Q_SLOTS:
    /** Queue or deliver one invocation received through the profile's native D-Bus service. */
    Q_SCRIPTABLE void Activate(const QStringList &arguments, const QString &workingDirectory, const QString &activationToken);

Q_SIGNALS:
    void activationRequested(const QStringList &arguments, const QString &workingDirectory, const QString &activationToken);

private:
    struct Request {
        QStringList arguments;
        QString workingDirectory;
        QString activationToken;
    };

    const QString mInstance;
    QDBusConnection mConnection;
    QString mError;
    QList<Request> mPending;
    bool mRegistered = false;
    bool mReady = false;
};
}
