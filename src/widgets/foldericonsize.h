/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>

class KConfigGroup;
class QAbstractItemView;

namespace KMail
{
/**
 * Sizes the icons in the folder list, which the primary-column accordions
 * share. The size is the inherited folder view's Icon Size setting, stored as
 * IconSize in the MainFolderView group.
 *
 * The folder view writes IconSize only when the user changes a folder view
 * setting, so an absent key means no saved choice and defaultIconSize applies.
 * Saving the default removes the key, as the sidebar and the Settings page
 * list do.
 */
namespace FolderIconSize
{
/** Icon size used until the user chooses one, in pixels. */
inline constexpr int defaultIconSize = 16;

/** Returns the icon sizes offered, in ascending order. */
[[nodiscard]] QList<int> iconSizes();

/**
 * Returns the size saved in @p group, or defaultIconSize when none is saved
 * or the saved size is not one of iconSizes().
 */
[[nodiscard]] int savedIconSize(const KConfigGroup &group);

/** Saves @p size in @p group. defaultIconSize removes the saved key. */
void save(KConfigGroup group, int size);

/** Applies the size saved in @p group to @p view. */
void apply(QAbstractItemView *view, const KConfigGroup &group);
} // namespace FolderIconSize
} // namespace KMail
