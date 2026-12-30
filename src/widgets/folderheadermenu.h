/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KConfigGroup>
#include <QObject>

class QMenu;
class QTreeView;
class QWidget;

namespace KMail
{
/**
 * The context menu of the folder list's column header, in place of the one
 * the inherited MailCommon folder view offers (#408).
 *
 * It keeps the inherited column, tooltip, and sorting choices and leaves out
 * Icon Size: View > Folder Icon Size and Settings > Appearance > Layout are
 * that setting's two places. The tooltip choice uses the wording of Settings,
 * Folder tooltips: Always or Never.
 *
 * The menu reads the current tooltip and sorting choices from the folder
 * view's MainFolderView group and asks for changes with signals, so its owner
 * saves them as the folder view does. Showing and hiding a column changes the
 * view directly, as the inherited menu did.
 */
class FolderHeaderMenu final : public QObject
{
    Q_OBJECT
public:
    /** MailCommon::FolderTreeWidget::ToolTipDisplayPolicy values offered. */
    static constexpr int toolTipsAlways = 0;
    static constexpr int toolTipsNever = 2;
    /** MailCommon::FolderTreeWidget::SortingPolicy values. */
    static constexpr int sortByCurrentColumn = 0;
    static constexpr int sortManually = 1;

    /**
     * Replaces the header context menu of @p view, and is deleted with it.
     * @p group is the MainFolderView group the folder view reads its tooltip
     * and sorting choices from.
     */
    FolderHeaderMenu(QTreeView *view, const KConfigGroup &group);
    ~FolderHeaderMenu() override;

    /** Returns a new menu with the header's choices, owned by @p parent. */
    [[nodiscard]] QMenu *createMenu(QWidget *parent);

Q_SIGNALS:
    /** The user chose Folder Tooltips: Always or Never. */
    void toolTipsPolicyRequested(int policy);
    /** The user chose how the folders are sorted. */
    void sortingPolicyRequested(int policy);

private:
    QTreeView *const mView;
    const KConfigGroup mGroup;
};
} // namespace KMail
