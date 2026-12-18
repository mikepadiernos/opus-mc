/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: BSD-3-Clause
*/

#pragma once

#include <QCryptographicHash>
#include <QString>

namespace OpusMCRuntime
{
inline QString profileNamespace()
{
    const auto value = qEnvironmentVariable("OPUS_MC_PROFILE_NAMESPACE");
    if (!qEnvironmentVariableIsSet("OPUS_MC_PROFILE_NAMESPACE")) {
        return {};
    }
    const auto instance = qEnvironmentVariable("AKONADI_INSTANCE");
    const auto hash = QCryptographicHash::hash(instance.toUtf8(), QCryptographicHash::Sha256).toHex().first(16);
    const auto expected = QStringLiteral("io.github.mikepadiernos.opus_mc.p") + QString::fromLatin1(hash);
    if (!instance.startsWith(QStringLiteral("opus-mc-")) || value != expected) {
        qFatal("Invalid Opus MC runtime profile namespace");
    }
    return value;
}

inline QString scopedName(const QString &legacy)
{
    const auto prefix = profileNamespace();
    if (prefix.isEmpty() || legacy.startsWith(prefix + QLatin1Char('.'))) {
        return legacy;
    }
    return prefix + QLatin1Char('.') + legacy;
}

inline QString transportService()
{
    const auto prefix = profileNamespace();
    return prefix.isEmpty() ? QStringLiteral("io.github.mikepadiernos.opus_mc.TransportManager") : prefix + QStringLiteral(".TransportManager");
}

inline QString transportPath()
{
    const auto prefix = profileNamespace();
    return prefix.isEmpty() ? QStringLiteral("/TransportManager") : QStringLiteral("/TransportManager/") + prefix.section(QLatin1Char('.'), -1);
}

inline const char *contract()
{
    static const auto value = profileNamespace().toUtf8();
    return value.constData();
}
}
