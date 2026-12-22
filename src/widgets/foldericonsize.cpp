/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "foldericonsize.h"

#include <KConfigGroup>

#include <QAbstractItemView>
#include <QSize>
#include <QString>

using namespace Qt::Literals::StringLiterals;

namespace KMail::FolderIconSize
{
namespace
{
constexpr auto iconSizeKey = "IconSize"_L1;
} // namespace

QList<int> iconSizes()
{
    return {16, 22, 32};
}

int savedIconSize(const KConfigGroup &group)
{
    const int size = group.readEntry(iconSizeKey, defaultIconSize);
    return iconSizes().contains(size) ? size : defaultIconSize;
}

void save(KConfigGroup group, int size)
{
    if (size == defaultIconSize) {
        group.revertToDefault(iconSizeKey);
    } else {
        group.writeEntry(iconSizeKey, size);
    }
}

void apply(QAbstractItemView *view, const KConfigGroup &group)
{
    const int size = savedIconSize(group);
    view->setIconSize(QSize(size, size));
}
} // namespace KMail::FolderIconSize
