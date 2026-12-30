/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KSharedConfig>

#include <QObject>
#include <QPointer>
#include <QString>

namespace KMail
{
class FilterTabBar;

/**
 * Remembers each folder's filter tab, by the folder's collection id, in the
 * app's configuration, as the folder's other view settings are kept. The tabs
 * themselves are shared by all folders.
 *
 * While a folder is shown, choosing a tab, or a tab following the filters,
 * remembers it for that folder; **All** forgets the folder's entry. Showing a
 * folder again chooses its tab, or **All** without one. When the tab cannot
 * filter that folder, **All** is chosen instead and restoreFolder() says why.
 * Nothing is remembered or chosen while the tabs are off or hidden.
 */
class FilterTabMemory : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *configGroupName = "FilterTabsPerFolder";

    FilterTabMemory(FilterTabBar *tabs, KSharedConfig::Ptr config, QObject *parent = nullptr);
    ~FilterTabMemory() override;

    /** Returns the name of the tab remembered for @p folder, or an empty string for All. */
    [[nodiscard]] QString tabFor(qint64 folder) const;

    /** Stops remembering until the next folder is shown; call before the folder changes, which resets the filters. */
    void leaveFolder();
    /** Remembers tab changes for @p folder from now on, without choosing its tab, as while the search is locked. */
    void followFolder(qint64 folder);
    /**
     * Chooses the tab remembered for @p folder, or All, and then follows the
     * folder as followFolder() does. @p folderReason, when not empty, says why
     * the folder cannot be filtered at all. Returns a message saying why All
     * was chosen instead of the folder's tab, or an empty string.
     */
    QString restoreFolder(qint64 folder, const QString &folderReason = {});
    /** Forgets @p folder's tab, such as when the folder is removed. */
    void forgetFolder(qint64 folder);

private:
    [[nodiscard]] bool active() const;
    void remember(int index);
    void renameTab(const QString &from, const QString &to);

    QPointer<FilterTabBar> mTabs;
    KSharedConfig::Ptr mConfig;
    /** The folder shown, or -1 between folders. */
    qint64 mFolder = -1;
};
} // namespace KMail
