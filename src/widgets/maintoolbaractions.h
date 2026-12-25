/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QObject>
#include <QPointer>

#include <array>

class KActionCollection;
class KActionMenu;
class QAction;
class QActionGroup;

namespace KMail
{
/**
 * Registers the default main toolbar actions from the toolbar contract in
 * docs/development/layout.md: feature buttons, Sync, and the Application menu.
 *
 * Every action is an ordinary entry in the action collection, so Configure
 * Toolbars can remove, reorder, rename, and re-icon it, and the shortcut editor
 * can bind it. Entries that wrap an existing command look it up by name and
 * follow its enabled and visible state; nothing here implements a second mail
 * command. The window's hamburger menu, also on the toolbar, gets the symbolic
 * icon the sidebar requires.
 */
class MainToolBarActions final : public QObject
{
    Q_OBJECT
public:
    /** Feature areas shown on the toolbar, in toolbar order. */
    enum class Feature {
        Mail,
        Calendar,
        Contacts,
        News,
        Tasks,
        Notes,
    };
    Q_ENUM(Feature)

    /** Action names, stable for kmmainwin.rc and saved toolbar layouts. */
    static constexpr const char *mailActionName = "opus_feature_mail";
    static constexpr const char *calendarActionName = "opus_feature_calendar";
    static constexpr const char *contactsActionName = "opus_feature_contacts";
    static constexpr const char *newsActionName = "opus_feature_news";
    static constexpr const char *tasksActionName = "opus_feature_tasks";
    static constexpr const char *notesActionName = "opus_feature_notes";
    static constexpr const char *syncActionName = "opus_sync";
    static constexpr const char *applicationMenuActionName = "opus_application_menu";
    static constexpr const char *networkMenuActionName = "opus_network";
    static constexpr const char *accountsActionName = "opus_accounts";
    static constexpr const char *activitiesActionName = "opus_activities";
    static constexpr const char *historyActionName = "opus_history";
    static constexpr const char *logsActionName = "opus_logs";

    /** Existing commands that the new entries wrap, looked up by name. */
    static constexpr const char *checkMailActionName = "check_mail";
    static constexpr const char *networkActionName = "akonadi_work_offline";
    static constexpr const char *folderHistoryActionName = "previous_folder";
    static constexpr const char *filterLogActionName = "filter_log_viewer";
    /** The window's KHamburgerMenu, re-iconed but otherwise left alone. */
    static constexpr const char *hamburgerMenuActionName = "hamburger_menu";

    /**
     * Adds the actions to @p collection. Call after the wrapped commands are
     * registered and before the XMLGUI client is built.
     */
    explicit MainToolBarActions(KActionCollection *collection, QObject *parent = nullptr);
    ~MainToolBarActions() override;

    [[nodiscard]] QAction *featureAction(Feature feature) const;
    [[nodiscard]] QAction *syncAction() const;
    [[nodiscard]] KActionMenu *applicationMenu() const;
    [[nodiscard]] QAction *networkAction() const;
    [[nodiscard]] QAction *accountsAction() const;
    [[nodiscard]] QAction *activitiesAction() const;
    [[nodiscard]] QAction *historyAction() const;
    [[nodiscard]] QAction *logsAction() const;

    /** Returns the active feature; only Mail exists today. */
    [[nodiscard]] Feature activeFeature() const;
    [[nodiscard]] bool isFeatureAvailable(Feature feature) const;

    /**
     * Marks a feature workspace as available or not. Unavailable features stay
     * on the toolbar, disabled, with a tooltip that explains why:
     * @p unavailableReason when given, otherwise a generic "not available yet".
     */
    void setFeatureAvailable(Feature feature, bool available, const QString &unavailableReason = {});

    /** Returns the translated name of @p feature, as its toolbar button shows it. */
    [[nodiscard]] static QString featureName(Feature feature);

    /** Reports background work for the Activities entry; zero means idle. */
    void setActiveOperationCount(int count);

    /** Reports failed operations not yet dismissed; shown while nothing runs. */
    void setFailedOperationCount(int count);

    /** Shows Logs only while debug logging is on, as layout.md requires. */
    void setDebugLoggingEnabled(bool enabled);

    /**
     * Re-finds wrapped commands that the main widget recreates, such as the
     * Work Offline action, after the GUI is rebuilt.
     */
    void refreshWrappedActions();

Q_SIGNALS:
    /** Requests a switch to an available feature. */
    void featureRequested(KMail::MainToolBarActions::Feature feature);
    /** Requests the Accounts window. */
    void accountsRequested();
    /** Requests the background-operation view behind Activities. */
    void activitiesRequested();

private:
    void createFeatureActions();
    void createSyncAction();
    void createApplicationMenu();
    void updateFeatureAction(Feature feature);
    void updateSyncAction();
    void updateNetworkAction();
    void updateActivitiesAction();
    void updateLogsAction();
    void followAction(QAction *wrapper, QAction *wrapped);
    [[nodiscard]] QAction *existingAction(const char *name) const;
    [[nodiscard]] static constexpr std::size_t index(Feature feature)
    {
        return static_cast<std::size_t>(feature);
    }

    KActionCollection *const mCollection;
    QActionGroup *const mFeatureGroup;
    std::array<QAction *, 6> mFeatureActions = {};
    std::array<bool, 6> mFeatureAvailable = {true, false, false, false, false, false};
    std::array<QString, 6> mUnavailableReasons = {};
    Feature mActiveFeature = Feature::Mail;
    QAction *mSyncAction = nullptr;
    KActionMenu *mApplicationMenu = nullptr;
    QAction *mNetworkAction = nullptr;
    QAction *mAccountsAction = nullptr;
    QAction *mActivitiesAction = nullptr;
    QAction *mHistoryAction = nullptr;
    QAction *mLogsAction = nullptr;
    QPointer<QAction> mCheckMailAction;
    QPointer<QAction> mWrappedNetworkAction;
    QMetaObject::Connection mNetworkConnection;
    QPointer<QAction> mFilterLogAction;
    int mActiveOperations = 0;
    int mFailedOperations = 0;
    bool mDebugLoggingEnabled = false;
};
} // namespace KMail
