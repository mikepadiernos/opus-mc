/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QKeySequence>
#include <QList>

class KActionCollection;

/**
 * Default keyboard shortcuts of the View actions that show and hide main
 * window areas and folder sections. Users can change them in Configure
 * Keyboard Shortcuts; Show Menubar keeps KDE's standard Ctrl+M, and account
 * sections have no default.
 */
namespace KMail::AreaShortcuts
{
struct Default {
    /** The action's name in the action collection. */
    const char *actionName;
    QKeySequence shortcut;
};

/** Returns the defaults: Ctrl+Alt+1 to Ctrl+Alt+7, in View menu order. */
[[nodiscard]] QList<Default> defaults();

/**
 * Sets the default shortcut of every action in @p collection that defaults()
 * lists. Call it before the GUI is built, so shortcuts the user saved
 * replace the defaults.
 */
void assignDefaults(KActionCollection *collection);
}
