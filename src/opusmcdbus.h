/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QCryptographicHash>
#include <QString>

namespace OpusMC
{
inline constexpr auto activationPath = "/OpusMC";
inline constexpr auto activationInterface = "io.github.mikepadiernos.opus_mc.Application";

/** Return the native application service for a named profile, never a KMail service. */
inline QString dbusServiceName(const QString &instance)
{
    const auto hash = QCryptographicHash::hash(instance.toUtf8(), QCryptographicHash::Sha256).toHex().first(16);
    return QStringLiteral("io.github.mikepadiernos.opus_mc.p") + QString::fromLatin1(hash);
}
}
