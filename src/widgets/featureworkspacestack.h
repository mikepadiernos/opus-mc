/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "maintoolbaractions.h"

#include <QMap>
#include <QPointer>
#include <QStackedWidget>
#include <QStringList>

#include <functional>

class KActionCollection;

namespace KMail
{
/**
 * Holds one workspace per feature in the main window's central area and shows
 * the active one, as the toolbar's feature buttons request.
 *
 * Mail is added when the window is built. Other workspaces are created on
 * first use from a factory, so a feature that is never opened costs nothing.
 *
 * While a workspace other than Mail is shown, the keyboard shortcuts of the
 * window's mail actions are blocked: they would otherwise act on the hidden
 * mail selection. Triggering an action from a menu still works, because it is
 * an explicit choice. Actions named in keptActionNames, and any action whose
 * name starts with "opus_", keep their shortcuts.
 */
class FeatureWorkspaceStack final : public QStackedWidget
{
    Q_OBJECT
public:
    using Feature = MainToolBarActions::Feature;
    /** Creates a workspace widget with the given parent. */
    using WorkspaceFactory = std::function<QWidget *(QWidget *parent)>;

    explicit FeatureWorkspaceStack(QWidget *parent = nullptr);
    ~FeatureWorkspaceStack() override;

    /**
     * Adds an existing widget as the workspace for @p feature and takes
     * ownership of it. The first workspace added becomes the current one.
     */
    void setWorkspace(Feature feature, QWidget *workspace);

    /** Registers how to create the workspace for @p feature on first use. */
    void setWorkspaceFactory(Feature feature, const WorkspaceFactory &factory);

    /** Returns whether @p feature has a workspace or a factory for one. */
    [[nodiscard]] bool hasWorkspace(Feature feature) const;

    /** Returns the workspace for @p feature if it has been created, else nullptr.
     */
    [[nodiscard]] QWidget *workspace(Feature feature) const;

    /**
     * Shows the workspace for @p feature, creating it first if needed.
     * @return the shown workspace, or nullptr when @p feature has none; the
     * current workspace then stays shown.
     */
    QWidget *showFeature(Feature feature);

    /** Returns the feature whose workspace is shown. */
    [[nodiscard]] Feature currentFeature() const;

    /**
     * Sets the collection whose shortcuts are blocked while Mail is hidden,
     * and the action names that always keep their shortcuts.
     */
    void setMailActions(KActionCollection *collection, const QStringList &keptActionNames);

    /** Returns whether the mail actions' shortcuts are currently blocked. */
    [[nodiscard]] bool mailShortcutsBlocked() const;

    /** Returns whether @p object is an action whose shortcut is blocked now. */
    [[nodiscard]] bool isBlockedAction(const QObject *object) const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void updateShortcutBlocking();

    QMap<Feature, QPointer<QWidget>> mWorkspaces;
    QMap<Feature, WorkspaceFactory> mFactories;
    Feature mCurrentFeature = Feature::Mail;
    QPointer<KActionCollection> mMailActions;
    QStringList mKeptActionNames;
    bool mBlocking = false;
};
} // namespace KMail
