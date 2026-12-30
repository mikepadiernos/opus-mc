/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>

class KMainWindow;
class KToolBar;
class QAction;
class QString;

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

/** Object name of the View > Show Main Toolbar action. */
inline constexpr const char *visibilityActionName = "view_show_main_toolbar";

/**
 * Creates View > Show Main Toolbar for @p window: a checkable action that
 * shows and hides the sidebar, which KMainWindow saves with the window state.
 * The sidebar is looked up when the action is used, so the action can be
 * created before the GUI. Call syncVisibilityAction() once the GUI is built.
 */
[[nodiscard]] QAction *createVisibilityAction(KMainWindow *window);

/**
 * Checks @p action when the sidebar of @p window is shown and keeps it in step
 * with the sidebar, also when the toolbar's own menu hides it. Does nothing
 * when the window has no sidebar.
 */
void syncVisibilityAction(KMainWindow *window, QAction *action);

/**
 * Creates a View menu action with @p text that shows and hides the toolbar
 * named @p name in @p window, as createVisibilityAction() does for the
 * sidebar. The composer and message windows use it for their toolbars, in
 * place of KXmlGui's Settings > Show Toolbar (#408). Call
 * syncToolBarVisibilityAction() once the GUI is built.
 */
[[nodiscard]] QAction *createToolBarVisibilityAction(KMainWindow *window, const QString &name, const QString &text);

/**
 * Checks @p action when the toolbar named @p name in @p window is shown
 * and keeps it in step with the toolbar. Does nothing when the window has no
 * such toolbar.
 */
void syncToolBarVisibilityAction(KMainWindow *window, const QString &name, QAction *action);
} // namespace SidebarPresentation
} // namespace KMail
