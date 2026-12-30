/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "sidebarpresentation.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KMainWindow>
#include <KToggleAction>
#include <KToolBar>
#include <QSignalBlocker>

namespace KMail::SidebarPresentation
{
namespace
{
KToolBar *namedToolBar(const KMainWindow *window, const QString &name)
{
    if (!window) {
        return nullptr;
    }
    // XMLGUI parents its toolbars to the main window, as KToolBar::mainWindow()
    // expects, so a direct-child lookup cannot find an embedded toolbar.
    return window->findChild<KToolBar *>(name, Qt::FindDirectChildrenOnly);
}
} // namespace

QList<int> iconSizes()
{
    // The standard small, medium, large, and huge KDE icon sizes.
    return {16, 22, 32, 48, 64};
}

KToolBar *sidebar(const KMainWindow *window)
{
    return namedToolBar(window, QLatin1StringView(toolBarName));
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

QAction *createVisibilityAction(KMainWindow *window)
{
    QAction *action = createToolBarVisibilityAction(window, QLatin1StringView(toolBarName), i18nc("@action:inmenu", "Show Main Toolbar"));
    action->setObjectName(QLatin1StringView(visibilityActionName));
    return action;
}

void syncVisibilityAction(KMainWindow *window, QAction *action)
{
    syncToolBarVisibilityAction(window, QLatin1StringView(toolBarName), action);
}

QAction *createToolBarVisibilityAction(KMainWindow *window, const QString &name, const QString &text)
{
    auto action = new KToggleAction(text, window);
    action->setChecked(true);
    QObject::connect(action, &QAction::toggled, window, [window, name](bool shown) {
        if (KToolBar *bar = namedToolBar(window, name)) {
            bar->setVisible(shown);
        }
    });
    return action;
}

void syncToolBarVisibilityAction(KMainWindow *window, const QString &name, QAction *action)
{
    KToolBar *bar = namedToolBar(window, name);
    if (!bar || !action) {
        return;
    }
    {
        const QSignalBlocker blocker(action);
        action->setChecked(!bar->isHidden());
    }
    // An XMLGUI rebuild keeps the toolbar, so connect only once.
    if (!bar->property("_kmail_visibility_action_synced").toBool()) {
        bar->setProperty("_kmail_visibility_action_synced", true);
        QObject::connect(bar, &QToolBar::visibilityChanged, action, [action, bar]() {
            // visibilityChanged also reports the window being shown or hidden, so read the toolbar's own state.
            const QSignalBlocker blocker(action);
            action->setChecked(!bar->isHidden());
        });
    }
}
} // namespace KMail::SidebarPresentation
