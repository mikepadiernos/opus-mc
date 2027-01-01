/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messagelistfactory.h"
#include "classicmessagelist.h"
#include "opusmessagelist.h"

namespace KMail
{
MessageListView *createMessageList(MessageListKind kind, const MessageListParts &parts, QObject *parent)
{
    switch (kind) {
    case MessageListKind::OpusMC: {
        auto list = new OpusMessageList(parts.entityTreeModel, parts.config, parts.parentWidget, parent);
        if (parts.itemFilter) {
            list->setItemFilter(parts.itemFilter, parts.itemFilterForFolder);
        }
        return list;
    }
    case MessageListKind::Classic:
        return new ClassicMessageList(parts.pane, parent);
    }
    return new ClassicMessageList(parts.pane, parent);
}
}
