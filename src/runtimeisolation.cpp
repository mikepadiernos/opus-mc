/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: BSD-3-Clause
*/

#include "runtimeisolation.h"
#include "profile_namespace.h"

#include <KGAPI/AccountManager>
#include <MailTransport/TransportManager>
#include <qt6keychain/keychain.h>

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibrary>
#include <QSet>
#include <QSettings>

#ifdef Q_OS_LINUX
#include <dlfcn.h>
#endif

namespace
{
QString verifyAgentConfiguration()
{
    QFile policy(qEnvironmentVariable("OPUS_MC_RUNTIME_POLICY"));
    if (!policy.open(QIODevice::ReadOnly)) {
        return QStringLiteral("Cannot read the desktop runtime agent policy: ") + policy.errorString();
    }
    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(policy.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject() || document.object().isEmpty()) {
        return QStringLiteral("Invalid desktop runtime agent policy");
    }
    QSet<QString> approved;
    QSet<QString> disabled;
    const auto agents = document.object();
    for (auto entry = agents.begin(); entry != agents.end(); ++entry) {
        const auto agent = entry.value().toObject();
        const auto disabledValue = agent.value(QStringLiteral("disabled"));
        if (!agent.value(QStringLiteral("id")).isString() || !agent.value(QStringLiteral("private")).isBool()
            || (!disabledValue.isUndefined() && !disabledValue.isBool())) {
            return QStringLiteral("Invalid desktop runtime agent policy entry: ") + entry.key();
        }
        (disabledValue.toBool() ? disabled : approved).insert(agent.value(QStringLiteral("id")).toString());
    }
    const auto configHome = qEnvironmentVariable("XDG_CONFIG_HOME");
    if (!QDir::isAbsolutePath(configHome)) {
        return QStringLiteral("Desktop runtime requires an absolute, isolated XDG_CONFIG_HOME");
    }
    auto configRoots = qEnvironmentVariable("XDG_CONFIG_DIRS", QStringLiteral("/etc/xdg")).split(QLatin1Char(':'), Qt::SkipEmptyParts);
    configRoots.prepend(configHome);
    for (const auto &root : configRoots) {
        if (QFileInfo::exists(root + QStringLiteral("/akonadi/agentsrc"))) {
            return QStringLiteral("An unscoped Akonadi agentsrc would override the named profile: ") + root + QStringLiteral("/akonadi/agentsrc");
        }
    }
    const auto instance = qEnvironmentVariable("AKONADI_INSTANCE");
    if (instance.contains(QLatin1Char('/')) || instance.contains(QLatin1Char('\\'))) {
        return QStringLiteral("Invalid Opus MC Akonadi instance path");
    }
    const auto path = configHome + QStringLiteral("/akonadi/instance/") + instance + QStringLiteral("/agentsrc");
    QSettings settings(path, QSettings::IniFormat);
    settings.beginGroup(QStringLiteral("Instances"));
    for (const auto &identifier : settings.childGroups()) {
        const auto type = settings.value(identifier + QStringLiteral("/AgentType")).toString();
        if (disabled.contains(type)) {
            qWarning().noquote() << "Disabled legacy agent" << identifier << "will not run; its configuration is retained";
            continue;
        }
        if (!approved.contains(type)) {
            return QStringLiteral("Desktop runtime cannot start unsupported agent %1 (%2); keep this profile in private-session mode").arg(identifier, type);
        }
    }
    if (settings.status() != QSettings::NoError) {
        return QStringLiteral("Cannot read the named Akonadi agent configuration: ") + path;
    }
    return {};
}
}

QString OpusMC::verifyRuntimeIsolation()
{
    const auto mode = qEnvironmentVariable("OPUS_MC_SESSION_MODE");
    if (mode.isEmpty()) {
        return QStringLiteral("Start Plasma Opus Mail Client through the opus-mc launcher");
    }
    if (mode == QLatin1String("private")) {
        return qEnvironmentVariableIsSet("OPUS_MC_PROFILE_NAMESPACE") ? QStringLiteral("A credential namespace requires desktop session mode") : QString();
    }
    if (mode != QLatin1String("desktop")) {
        return QStringLiteral("Invalid Opus MC session mode: ") + mode;
    }
    if (!qEnvironmentVariableIsSet("OPUS_MC_PROFILE_NAMESPACE")) {
        return QStringLiteral("Desktop session mode requires an isolated Opus MC credential namespace");
    }
    const auto expected = OpusMCRuntime::profileNamespace().toUtf8();
#ifndef Q_OS_LINUX
    return QStringLiteral("The isolated desktop runtime currently supports Linux only");
#else
    const struct {
        const char *library;
        const char *symbol;
        const void *origin;
    } dependencies[] = {
        {"qt6keychain", "opusmc_keychain_profile_namespace", &QKeychain::Job::staticMetaObject},
        {"KPim6GAPICore", "opusmc_kgapi_profile_namespace", &KGAPI2::AccountManager::staticMetaObject},
        {"KPim6MailTransport", "opusmc_transport_profile_namespace", &MailTransport::TransportManager::staticMetaObject},
    };
    for (const auto &dependency : dependencies) {
        Dl_info origin{};
        if (!dladdr(dependency.origin, &origin) || !origin.dli_fname) {
            return QStringLiteral("Cannot identify the loaded runtime dependency: ") + QString::fromLatin1(dependency.library);
        }
        QLibrary library(QString::fromUtf8(origin.dli_fname));
        library.setLoadHints(QLibrary::PreventUnloadHint);
        if (!library.load()) {
            return QStringLiteral("Cannot load private runtime dependency %1: %2").arg(QString::fromLatin1(dependency.library), library.errorString());
        }
        const auto contract = reinterpret_cast<const char *(*)()>(library.resolve(dependency.symbol));
        if (!contract || QByteArray(contract()) != expected) {
            return QStringLiteral("Dependency %1 does not provide the required profile-isolation contract; reinstall opus-mc")
                .arg(QString::fromLatin1(dependency.library));
        }
    }
    return verifyAgentConfiguration();
#endif
}
