/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QIcon>

namespace KMail::AccentFolderIcon
{
/**
 * Wraps a folder icon so its colour follows the application palette's accent,
 * as Breeze folder icons do through `ColorScheme-Accent`. Icon themes that bake
 * in a folder colour are recoloured too.
 *
 * Only the icon's dominant hue is recoloured; greys, outlines, other hues, and
 * transparency are kept, and lightness differences within the dominant hue are
 * preserved. Selected pixmaps blend the accent with the highlighted-text colour
 * as KIconColors does; disabled pixmaps are left to the source icon. Colours
 * are read when the icon is drawn, so accent changes apply on the next repaint.
 *
 * @param icon a themed icon; folder icons are those named "folder",
 *        "mail-folder", or "inode-directory", or any of their variants
 * @returns the wrapped icon, or @p icon itself when it is null or not a folder
 *          icon
 */
[[nodiscard]] QIcon followAccent(const QIcon &icon);
}
