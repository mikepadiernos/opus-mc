/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>

class KMainWindow;
class KToolBar;

namespace KMail
{
/**
 * Reads and changes how the main toolbar sidebar presents its buttons: the
 * icon size and whether labels show beside the icons.
 *
 * It works on KToolBar's own settings, the ones its context menu changes, and
 * saves them in the window's state configuration, so Settings, the context
 * menu, and saved layouts always agree. The defaults come from kmmainwin.rc;
 * a choice equal to them is stored as "no override". Toolbar placement is
 * never read or changed here.
 */
namespace SidebarPresentation
{
/** Object name of the sidebar toolbar in kmmainwin.rc. */
inline constexpr const char *toolBarName = "mainToolBar";
/** Icon size from kmmainwin.rc, in pixels. */
inline constexpr int defaultIconSize = 22;
/** Labels are off by default, as kmmainwin.rc sets iconText="icononly". */
inline constexpr bool defaultShowLabels = false;

/**
 * Returns the icon sizes Settings offers, in ascending order. The list always
 * contains defaultIconSize.
 */
[[nodiscard]] QList<int> iconSizes();

/**
 * Returns the sidebar of @p window, or nullptr when the window has none.
 * Unlike KMainWindow::toolBar(), this never creates a toolbar.
 */
[[nodiscard]] KToolBar *sidebar(const KMainWindow *window);

/** Returns the current icon size of @p sidebar, in pixels. */
[[nodiscard]] int iconSize(const KToolBar *sidebar);

/** Returns whether @p sidebar shows any text with its buttons. */
[[nodiscard]] bool showsLabels(const KToolBar *sidebar);

/**
 * Applies @p size and @p showLabels to the sidebar of @p window and saves the
 * window state, so an XMLGUI rebuild or restart keeps them.
 *
 * Labels show beside the icons; Qt mirrors them in right-to-left layouts. A
 * text style chosen in the context menu, such as text under icons, is kept
 * when @p showLabels matches the current state. Does nothing when @p window
 * has no sidebar.
 *
 * @return true when the sidebar exists and the settings were saved.
 */
bool apply(KMainWindow *window, int size, bool showLabels);
} // namespace SidebarPresentation
} // namespace KMail
