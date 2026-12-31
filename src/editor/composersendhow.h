/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

/**
 * How the composer's D-Bus send(int how) sends the message.
 */
namespace KMail::ComposerSendHow
{
enum class Method {
    Now,
    Later,
};

/**
 * Returns the method for @p how: 1 sends now and 2 queues the message. 0, the
 * default, and any other value follow the "send immediately" setting
 * (MessageComposerSettings::sendImmediate()), passed as @p sendImmediate.
 */
[[nodiscard]] constexpr Method method(int how, bool sendImmediate)
{
    switch (how) {
    case 1:
        return Method::Now;
    case 2:
        return Method::Later;
    default:
        return sendImmediate ? Method::Now : Method::Later;
    }
}
}
