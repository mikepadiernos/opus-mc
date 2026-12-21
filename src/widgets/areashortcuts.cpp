/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "areashortcuts.h"

#include <KActionCollection>
#include <QAction>

namespace KMail::AreaShortcuts
{
QList<Default> defaults()
{
    // Ctrl+Alt with a digit is free in KMail and in Plasma's default global shortcuts.
    return {
        {"view_show_main_toolbar", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_1)},
        {"view_show_folder_list", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_2)},
        {"view_show_message_preview", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_3)},
        {"options_show_statusbar", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_4)},
        {"view_show_unified_section", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_5)},
        {"view_show_snoozed_section", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_6)},
        {"view_local_folder_section", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_7)},
    };
}

void assignDefaults(KActionCollection *collection)
{
    if (!collection) {
        return;
    }
    for (const Default &entry : defaults()) {
        if (QAction *action = collection->action(QLatin1StringView(entry.actionName))) {
            collection->setDefaultShortcut(action, entry.shortcut);
        }
    }
}
}
