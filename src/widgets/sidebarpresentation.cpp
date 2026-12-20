/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "sidebarpresentation.h"

#include <KConfigGroup>
#include <KMainWindow>
#include <KToolBar>

namespace KMail::SidebarPresentation
{
QList<int> iconSizes()
{
    // The standard small, medium, large, and huge KDE icon sizes.
    return {16, 22, 32, 48, 64};
}

KToolBar *sidebar(const KMainWindow *window)
{
    if (!window) {
        return nullptr;
    }
    // XMLGUI parents its toolbars to the main window, as KToolBar::mainWindow()
    // expects, so a direct-child lookup cannot find an embedded toolbar.
    return window->findChild<KToolBar *>(QLatin1StringView(toolBarName), Qt::FindDirectChildrenOnly);
}

int iconSize(const KToolBar *sidebar)
{
    return sidebar->iconSize().width();
}

bool showsLabels(const KToolBar *sidebar)
{
    return sidebar->toolButtonStyle() != Qt::ToolButtonIconOnly;
}

bool apply(KMainWindow *window, int size, bool showLabels)
{
    KToolBar *bar = sidebar(window);
    if (!bar) {
        return false;
    }
    // setIconDimensions() records a user choice, as the context menu does;
    // saveMainWindowSettings() drops it again when it equals the rc default.
    bar->setIconDimensions(size);
    if (showLabels != showsLabels(bar)) {
        bar->setToolButtonStyle(showLabels ? Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly);
    }
    // Save now: an XMLGUI rebuild restores the saved state, and the autosave
    // timer may not have fired yet.
    KConfigGroup state = window->stateConfigGroup();
    window->saveMainWindowSettings(state);
    state.syncNow();
    return true;
}
} // namespace KMail::SidebarPresentation
