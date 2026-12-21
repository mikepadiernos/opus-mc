/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "widgets/maintoolbaractions.h"

#include <KSharedConfig>

#include <QList>
#include <QObject>

#include <array>

namespace KMail
{
/**
 * Decides which feature areas the application may activate.
 *
 * A feature is active only when three independent conditions hold:
 *
 * - **Built:** its code is compiled in. A runtime setting cannot enable a
 *   feature that is compiled out.
 * - **Enabled:** the user has it turned on. The choice is saved in the
 *   "Features" configuration group; a value equal to the default is stored as
 *   no override.
 * - **Backend available:** the service it depends on, such as an Akonadi
 *   resource, is present. Feature adapters report this; it defaults to true.
 *
 * Mail is the baseline and is always built, enabled, and available. Enabling
 * one feature never enables another.
 *
 * The registry only answers questions and announces changes. Callers own what
 * a change means: the main window hides or explains unavailable toolbar
 * entries and leaves an existing workspace alive, so unsaved edits in it are
 * not lost when a feature is turned off. Nothing here creates workspaces,
 * registers handlers, or starts jobs.
 */
class FeatureRegistry final : public QObject
{
    Q_OBJECT
public:
    using Feature = MainToolBarActions::Feature;

    /** Why a feature is or is not active, in the order the checks apply. */
    enum class State {
        NotBuilt,
        Disabled,
        BackendUnavailable,
        Available,
    };
    Q_ENUM(State)

    static constexpr const char *configGroupName = "Features";

    /** Returns the features compiled into this build. Mail is always among them. */
    [[nodiscard]] static QList<Feature> compiledFeatures();

    /** Returns every feature, in toolbar order. */
    [[nodiscard]] static QList<Feature> allFeatures();

    /** Returns the configuration key that stores the user choice for @p feature. */
    [[nodiscard]] static QString configKey(Feature feature);

    /**
     * Returns whether @p feature is on until the user chooses otherwise.
     *
     * Every area defaults on, so it is turned on as soon as it is available:
     * built, with its service present. A user's choice to turn it off is kept.
     */
    [[nodiscard]] static bool defaultEnabled(Feature feature);

    /**
     * Reads the saved choices from @p config. @p built lists the compiled
     * features; tests pass their own list to cover compiled-out cases.
     */
    explicit FeatureRegistry(KSharedConfig::Ptr config, const QList<Feature> &built = compiledFeatures(), QObject *parent = nullptr);
    ~FeatureRegistry() override;

    [[nodiscard]] bool isBuilt(Feature feature) const;
    [[nodiscard]] bool isEnabled(Feature feature) const;
    [[nodiscard]] bool isBackendAvailable(Feature feature) const;
    [[nodiscard]] State state(Feature feature) const;

    /** Returns whether @p feature may be activated: state() is Available. */
    [[nodiscard]] bool isActive(Feature feature) const;

    /**
     * Returns a user-visible sentence explaining why @p feature is not active,
     * or an empty string when it is.
     */
    [[nodiscard]] QString unavailableReason(Feature feature) const;

    /**
     * Saves the user choice for @p feature and applies it at once. Mail cannot
     * be turned off. The choice is saved even for a compiled-out feature, so a
     * build that includes it later honours it, but such a feature stays
     * NotBuilt.
     */
    void setEnabled(Feature feature, bool enabled);

    /** Records whether the backend that @p feature needs is present. Ignored for Mail. */
    void setBackendAvailable(Feature feature, bool available);

    /**
     * Re-reads the saved choices, for example after the Settings window or
     * another instance changed them, and announces any state that changed.
     */
    void reload();

Q_SIGNALS:
    /** Emitted once for each feature whose state() changed. */
    void stateChanged(KMail::FeatureRegistry::Feature feature, KMail::FeatureRegistry::State state);

private:
    static constexpr std::size_t featureCount = 6;
    [[nodiscard]] static constexpr std::size_t index(Feature feature)
    {
        return static_cast<std::size_t>(feature);
    }
    [[nodiscard]] std::array<State, featureCount> states() const;
    void announceChanges(const std::array<State, featureCount> &before);
    void readConfig();

    KSharedConfig::Ptr mConfig;
    std::array<bool, featureCount> mBuilt = {};
    std::array<bool, featureCount> mEnabled = {};
    std::array<bool, featureCount> mBackendAvailable = {};
};

/**
 * Keeps the toolbar's feature buttons and the workspace stack in step with
 * @p registry for as long as all three exist.
 *
 * A feature button is available only when the feature is active and the stack
 * has a workspace for it; otherwise its tooltip gives the registry's reason.
 * When the feature on screen stops being active, the stack returns to Mail. The
 * hidden workspace is kept, with any unsaved edits, and comes back unchanged if
 * the feature is turned on again.
 */
void bindFeatureShell(FeatureRegistry *registry, MainToolBarActions *toolBar, class FeatureWorkspaceStack *stack);
} // namespace KMail
