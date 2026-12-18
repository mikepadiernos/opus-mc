/*
    SPDX-FileCopyrightText: 2026 Opus MC contributors
    SPDX-License-Identifier: BSD-3-Clause
*/

#include "runtimeisolation.h"

#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    if (qEnvironmentVariable("OPUS_MC_SESSION_MODE") != QStringLiteral("desktop")) {
        QTextStream(stderr) << "opus-mc: the desktop runtime check requires desktop session mode\n";
        return 1;
    }
    const auto error = OpusMC::verifyRuntimeIsolation();
    if (!error.isEmpty()) {
        QTextStream(stderr) << "opus-mc: " << error << '\n';
        return 1;
    }
    return 0;
}
