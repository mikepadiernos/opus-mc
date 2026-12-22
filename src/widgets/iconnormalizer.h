/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QIcon>
#include <QList>
#include <QPixmap>
#include <QRect>

class QImage;
class QWidget;

/**
 * Normalizes the visible size of icons.
 *
 * Icon themes draw icons of one nominal size at different visible sizes: Breeze,
 * for example, has 32 px artwork that fills its canvas for some symbolic icons and
 * only smaller fixed sizes, drawn in the middle of the canvas, for others. A
 * normalized icon is drawn at its requested size, its visible content is measured,
 * and the content is scaled and centred so that its larger dimension matches the
 * extent that reference icons share at that size.
 */
namespace KMail::IconNormalizer
{
/** The parts of the application whose icons can be normalized separately. */
enum class Area {
    /** The main toolbar, also when it is placed as a sidebar. */
    MainToolBar,
    /** Every other toolbar, such as the composer's. */
    ToolBars,
    /** The status bar of a main window. */
    StatusBar,
    /** Menus, context menus, and the menu bar. */
    Menus,
    /** The folder list and the folder accordion's section headers. */
    FolderList,
    /** The Settings window's page list. */
    SettingsList,
    /** Every other widget, such as buttons, tabs, and lists in dialogs. */
    Other,
};

/** Every area, in the order Settings lists them. */
[[nodiscard]] QList<Area> areas();

/**
 * Returns the smallest rectangle that holds every pixel of @p image whose alpha
 * is above a small threshold, so that faint antialiasing does not count as
 * content; an empty rectangle when the image is fully transparent.
 */
[[nodiscard]] QRect visibleBounds(const QImage &image);

/**
 * Returns the visible extent, the larger dimension of the visible bounds in
 * device pixels, that icons drawn at @p size and @p scale are normalized to.
 *
 * The extent is the median extent of the reference icons at that size and
 * scale: by default the theme's Network, Activities, History, Logs, and Calendar
 * symbolic icons. Results are cached per icon theme, size, and scale.
 *
 * @returns the extent, or 0 when no reference icon is available, in which case
 *          icons are drawn unchanged
 */
[[nodiscard]] int referenceExtent(const QSize &size, qreal scale);

/**
 * Replaces the reference icons that referenceExtent() measures, for tests.
 * @param icons the icons to measure; an empty list restores the theme icons
 */
void setReferenceIconsForTesting(const QList<QIcon> &icons);

/**
 * Returns @p pixmap with its visible content scaled, keeping its aspect ratio,
 * and centred on a canvas of the same size, so that the content's larger
 * dimension is @p extent device pixels.
 *
 * Content already within one pixel, or a tenth of @p extent if that is more, of
 * @p extent is returned unchanged, so near-matching icons stay crisp. A fully
 * transparent pixmap or a non-positive @p extent is returned unchanged too.
 */
[[nodiscard]] QPixmap normalizedPixmap(const QPixmap &pixmap, int extent);

/**
 * Wraps @p icon so that every pixmap it draws is normalized to
 * referenceExtent() for the requested size and scale. The wrapped icon keeps
 * the source icon's name, sizes, modes, and states, and reads the theme when
 * it is drawn, so theme, palette, and size changes apply on the next repaint.
 *
 * @returns the wrapped icon, or @p icon itself when it is null or already
 *          normalized
 */
[[nodiscard]] QIcon normalized(const QIcon &icon);

/** Returns whether @p icon was returned by normalized(). */
[[nodiscard]] bool isNormalized(const QIcon &icon);

/**
 * Marks @p widget and its descendants as belonging to @p area, for widgets
 * whose area cannot be told from their type, such as the folder list.
 */
void setArea(QWidget *widget, Area area);

/**
 * Returns the area that @p widget belongs to: the nearest ancestor, including
 * @p widget itself, that is a menu, status bar, or toolbar, or that setArea()
 * marked; Area::Other when there is none or @p widget is null. A toolbar named
 * `mainToolBar` is Area::MainToolBar.
 */
[[nodiscard]] Area areaOf(const QWidget *widget);
}
