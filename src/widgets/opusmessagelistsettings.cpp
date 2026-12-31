/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "opusmessagelistsettings.h"

#include <KConfigGroup>
#include <MailCommon/FolderSettings>
#include <kconfig_version.h>

using namespace Qt::Literals::StringLiterals;
using namespace KMail;

namespace
{
const QString ascending = u"Ascending"_s;
const QString descending = u"Descending"_s;

KConfigGroup folderGroup(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder)
{
    return KConfigGroup(config, MailCommon::FolderSettings::configGroupName(folder));
}

/** Writes @p value, or removes the entry when it is the default. */
template<typename T>
void writeOrForget(KConfigGroup &group, const char *key, const T &value, const T &defaultValue)
{
    if (value == defaultValue) {
        group.deleteEntry(key);
    } else {
        group.writeEntry(key, value);
    }
}

void syncNow(KConfigGroup &group)
{
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}
}

OpusMessageListFolderSettings OpusMessageListFolderSettings::read(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder)
{
    OpusMessageListFolderSettings settings;
    if (!config || !folder.isValid()) {
        return settings;
    }
    const KConfigGroup group = folderGroup(config, folder);
    settings.threaded = group.readEntry(threadedKey, settings.threaded);
    settings.sortOrder = group.readEntry(sortOrderKey, descending) == ascending ? Qt::AscendingOrder : Qt::DescendingOrder;
    settings.dateGroups = group.readEntry(dateGroupsKey, settings.dateGroups);
    return settings;
}

void OpusMessageListFolderSettings::write(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder) const
{
    if (!config || !folder.isValid()) {
        return;
    }
    const OpusMessageListFolderSettings defaults;
    KConfigGroup group = folderGroup(config, folder);
    writeOrForget(group, threadedKey, threaded, defaults.threaded);
    writeOrForget(group, sortOrderKey, sortOrder == Qt::AscendingOrder ? ascending : descending, descending);
    writeOrForget(group, dateGroupsKey, dateGroups, defaults.dateGroups);
    syncNow(group);
}

Akonadi::Item::Id OpusMessageListFolderSettings::lastSelected(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder)
{
    if (!config || !folder.isValid()) {
        return -1;
    }
    return folderGroup(config, folder).readEntry(lastSelectedKey, Akonadi::Item::Id(-1));
}

void OpusMessageListFolderSettings::setLastSelected(const KSharedConfig::Ptr &config, const Akonadi::Collection &folder, Akonadi::Item::Id item)
{
    if (!config || !folder.isValid()) {
        return;
    }
    KConfigGroup group = folderGroup(config, folder);
    if (group.readEntry(lastSelectedKey, Akonadi::Item::Id(-1)) == item) {
        return;
    }
    writeOrForget(group, lastSelectedKey, item, Akonadi::Item::Id(-1));
    syncNow(group);
}
