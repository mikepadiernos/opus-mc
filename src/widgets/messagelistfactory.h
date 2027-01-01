/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KSharedConfig>

#include <functional>

class QAbstractItemModel;
class QAbstractProxyModel;
class QObject;
class QWidget;

namespace Akonadi
{
class Collection;
}

namespace MessageList
{
class Pane;
}

namespace KMail
{
class MessageListView;

/** The two message lists (#401). */
enum class MessageListKind {
    /** The Opus MC message list, KMail::OpusMessageList. */
    OpusMC,
    /** The Classic message list, the inherited messagelib one, KMail::ClassicMessageList. */
    Classic,
};

/** What the message lists are built from; each kind uses only its own parts. */
struct MessageListParts {
    /** Classic: the inherited pane the list wraps. */
    MessageList::Pane *pane = nullptr;
    /** Opus MC: the Akonadi entity tree model of folders and messages, the one the pane shows. */
    QAbstractItemModel *entityTreeModel = nullptr;
    /** Opus MC: where per-folder settings are kept; the app's configuration when null. */
    KSharedConfig::Ptr config;
    /** Opus MC: the parent of the list's widget. */
    QWidget *parentWidget = nullptr;
    /**
     * Opus MC: a proxy to put over the entity tree model, leaving out messages
     * before they are threaded, as the Classic list's storage filters them
     * (the main window's snooze filter), and what prepares it for each folder.
     * The list takes the filter.
     */
    QAbstractProxyModel *itemFilter = nullptr;
    std::function<void(QAbstractProxyModel *filter, const Akonadi::Collection &folder)> itemFilterForFolder;
};

/**
 * Creates the message list of @p kind from @p parts, as a child of @p parent.
 * The one place that chooses between the lists, so the View and Settings
 * choice can switch them.
 */
[[nodiscard]] MessageListView *createMessageList(MessageListKind kind, const MessageListParts &parts, QObject *parent);
}
