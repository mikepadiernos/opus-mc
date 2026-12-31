/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QtGlobal>

#include <ctime>

/**
 * Sets the system time zone while it exists, as if the computer were
 * elsewhere, and puts the previous one back afterwards (#602).
 */
class SystemZone
{
public:
    explicit SystemZone(const QByteArray &id)
        : mWasSet(qEnvironmentVariableIsSet("TZ"))
        , mWas(qgetenv("TZ"))
    {
        qputenv("TZ", id);
        tzset();
    }
    ~SystemZone()
    {
        if (mWasSet) {
            qputenv("TZ", mWas);
        } else {
            qunsetenv("TZ");
        }
        tzset();
    }
    SystemZone(const SystemZone &) = delete;
    SystemZone &operator=(const SystemZone &) = delete;

private:
    const bool mWasSet;
    const QByteArray mWas;
};
