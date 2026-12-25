/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QProxyStyle>

namespace KMail::StyleChain
{
/**
 * Returns the first style of type T in the chain that starts at @p style,
 * following each QProxyStyle to the style it wraps, or nullptr. The
 * application style can wrap several proxies, such as icon normalization and
 * line visibility, in either order.
 */
template<typename T>
[[nodiscard]] T *find(QStyle *style)
{
    while (style) {
        if (auto found = qobject_cast<T *>(style)) {
            return found;
        }
        auto proxy = qobject_cast<QProxyStyle *>(style);
        style = proxy ? proxy->baseStyle() : nullptr;
    }
    return nullptr;
}
}
