/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/Item>
#include <KSharedConfig>

#include <qnamespace.h>

namespace KMail
{
/**
 * How the Opus MC message list shows one folder (#401): threads, sort order,
 * and date groups, plus the message it last selected there.
 *
 * Kept in the folder's own group of the app's configuration ("Folder-<id>",
 * as MailCommon::FolderSettings names it), beside the folder's other view
 * settings such as its message format. A value equal to the default is not
 * written, so a folder nobody changed has no entries. The Classic list keeps
 * its own per-folder aggregations and sorting in messagelib's settings; these
 * apply to the Opus MC list only.
 */
struct OpusMessageListFolderSettings {
    /** Replies are grouped under the message they answer; otherwise the list is flat. */
    bool threaded = true;
    /** Descending shows the newest messages first. */
    Qt::SortOrder sortOrder = Qt::DescendingOrder;
    /** Rows are grouped under Today, Yesterday, This Week, and so on. */
    bool dateGroups = true;

    [[nodiscard]] bool operator==(const OpusMessageListFolderSettings &other) const = default;

    [[nodiscard]] static OpusMessageListFolderSettings read(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder);
    /** Saves these settings for @p folder; does nothing for an invalid folder. */
    void write(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder) const;

    /** The message last selected in @p folder, or -1. */
    [[nodiscard]] static Akonadi::Item::Id lastSelected(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder);
    /** Remembers @p item as the message last selected in @p folder; -1 forgets it. */
    static void setLastSelected(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder, Akonadi::Item::Id item);

    static constexpr const char *threadedKey = "OpusMessageListThreaded";
    static constexpr const char *sortOrderKey = "OpusMessageListSortOrder";
    static constexpr const char *dateGroupsKey = "OpusMessageListDateGroups";
    static constexpr const char *lastSelectedKey = "OpusMessageListLastSelected";
};
}
