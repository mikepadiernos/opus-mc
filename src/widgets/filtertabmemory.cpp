/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "filtertabmemory.h"
#include "filtertabbar.h"

#include <KConfigGroup>
#include <KLocalizedString>

namespace KMail
{
FilterTabMemory::FilterTabMemory(FilterTabBar *tabs, KSharedConfig::Ptr config, QObject *parent)
    : QObject(parent)
    , mTabs(tabs)
    , mConfig(std::move(config))
{
    if (mTabs) {
        connect(mTabs, &FilterTabBar::activeTabChanged, this, &FilterTabMemory::remember);
        connect(mTabs, &FilterTabBar::tabRenamed, this, &FilterTabMemory::renameTab);
    }
}

FilterTabMemory::~FilterTabMemory() = default;

QString FilterTabMemory::tabFor(qint64 folder) const
{
    return mConfig->group(QLatin1StringView(configGroupName)).readEntry(QString::number(folder), QString());
}

bool FilterTabMemory::active() const
{
    // Off, or hidden by the Classic search row.
    return mTabs && mTabs->isOn() && !mTabs->isHidden();
}

void FilterTabMemory::leaveFolder()
{
    mFolder = -1;
}

void FilterTabMemory::followFolder(qint64 folder)
{
    mFolder = folder;
}

QString FilterTabMemory::restoreFolder(qint64 folder, const QString &folderReason)
{
    // Choosing the tab below is not a choice to remember.
    mFolder = -1;
    QString message;
    if (active()) {
        const QString name = tabFor(folder);
        int index = name.isEmpty() ? 0 : mTabs->indexOfTab(name);
        if (index < 0) {
            // The tab was closed since.
            forgetFolder(folder);
            index = 0;
        } else if (index > 0) {
            const QString reason = folderReason.isEmpty() ? mTabs->unavailableReason(index) : folderReason;
            if (!reason.isEmpty()) {
                // The folder keeps its tab, for when the tab can filter it again.
                message = i18nc("@info:status %1 is the All filter tab, %2 another filter tab, %3 why that tab cannot be used",
                                "Showing %1 instead of %2: %3",
                                mTabs->tabs().constFirst().name,
                                name,
                                reason);
                index = 0;
            }
        }
        mTabs->restoreTab(index);
    }
    mFolder = folder;
    return message;
}

void FilterTabMemory::forgetFolder(qint64 folder)
{
    KConfigGroup group = mConfig->group(QLatin1StringView(configGroupName));
    const QString key = QString::number(folder);
    if (group.hasKey(key)) {
        group.deleteEntry(key);
        group.sync();
    }
}

void FilterTabMemory::remember(int index)
{
    if (mFolder < 0 || !active()) {
        return;
    }
    const QList<FilterTabBar::Tab> tabs = mTabs->tabs();
    // All is the default, so it is not kept.
    const QString name = index > 0 && index < tabs.size() ? tabs.at(index).name : QString();
    KConfigGroup group = mConfig->group(QLatin1StringView(configGroupName));
    const QString key = QString::number(mFolder);
    if (group.readEntry(key, QString()) == name) {
        return;
    }
    if (name.isEmpty()) {
        group.deleteEntry(key);
    } else {
        group.writeEntry(key, name);
    }
    group.sync();
}

void FilterTabMemory::renameTab(const QString &from, const QString &to)
{
    KConfigGroup group = mConfig->group(QLatin1StringView(configGroupName));
    const QMap<QString, QString> entries = group.entryMap();
    bool changed = false;
    for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
        if (it.value() == from) {
            group.writeEntry(it.key(), to);
            changed = true;
        }
    }
    if (changed) {
        group.sync();
    }
}
} // namespace KMail

#include "moc_filtertabmemory.cpp"
