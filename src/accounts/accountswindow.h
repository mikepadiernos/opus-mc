/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDialog>
#include <QPointer>

class KMessageWidget;
class QAction;
class QLabel;
class QSortFilterProxyModel;
class QToolButton;
class QTreeView;
class QUrl;

namespace Akonadi
{
class AgentInstance;
}

namespace KMail
{
class AccountColors;
class AccountListModel;
struct AccountRecord;
class AccountSyncTracker;
class FeatureRegistry;
namespace NextcloudSignIn
{
struct Credentials;
struct SignIn;
enum class Service;
}

/**
 * The Accounts window (#57): every account Opus MC keeps on this computer,
 * with the areas it serves and whether it is ready, syncing, offline, or needs
 * attention. It is separate from Settings, does not block the main window, and
 * follows account changes while open. Opening it only reads the account list;
 * it starts no area and no network job.
 */
class AccountsWindow : public QDialog
{
    Q_OBJECT
public:
    /**
     * @p features, when given, marks accounts' areas that are off. @p colors,
     * when given, shows and sets account colors.
     */
    explicit AccountsWindow(FeatureRegistry *features, AccountColors *colors = nullptr, QWidget *parent = nullptr);
    ~AccountsWindow() override;

    [[nodiscard]] static AccountRecord recordFor(const Akonadi::AgentInstance &instance);

    /**
     * Shows which accounts' sign-in was refused and when each last synced,
     * from @p tracker, and follows its changes (#458).
     */
    void setSyncTracker(AccountSyncTracker *tracker);

    /**
     * Selects the account @p identifier and signs in to it again: through
     * the browser for Gmail, else in the account's settings, after which it
     * syncs.
     */
    void signIn(const QString &identifier);

Q_SIGNALS:
    /** Asks for the mail account wizard, which the main window runs. */
    void mailAccountRequested();

private:
    void loadAccounts();
    void updateAccount(const Akonadi::AgentInstance &instance);
    void updateInactiveAreas();
    void updateEmptyState();
    void readOfflineLimit(const Akonadi::AgentInstance &instance);
    void updateOfflineLimitMessage();
    void keepEverythingOffline();
    void updateAccountActions();
    /** Returns the identifier of the current account, or an empty string. */
    [[nodiscard]] QString currentAccount() const;
    void syncCurrentAccount();
    void toggleCurrentAccountOnline();
    void configureCurrentAccount();
    /** Opens the settings of @p instance; returns whether its own settings dialog was accepted. */
    bool openSettings(const Akonadi::AgentInstance &instance);
    /** Applies the tracker's sign-in state and last sync of the account @p identifier. */
    void updateSyncState(const QString &identifier);
    void addOtherAccount();
    /**
     * Asks for a Google address, then sets up what the user chose (#500):
     * calendars, contacts, and tasks first, in that account's own settings,
     * then Gmail, which is added once its sign-in is confirmed (#506).
     */
    void addGoogleAccount();
    void removeCurrentAccount();
    /**
     * Removes @p instance, a Nextcloud account that signs in as @p signIn, and
     * deletes the app password it kept in the keychain unless @p shared, when
     * another account still uses it. With @p revoke, first revokes the app
     * password on the server, so it stops working everywhere.
     */
    void removeNextcloudAccount(const Akonadi::AgentInstance &instance, const NextcloudSignIn::SignIn &signIn, bool shared, bool revoke);
    /**
     * Signs in to a Nextcloud server once, then sets up each service the user
     * chose (#374): one DAV account for Calendar, Tasks, and Contacts, and a
     * News, Notes, and Deck account each, reusing one that already syncs the
     * same user and server.
     */
    void addNextcloudAccount();
    /**
     * Sets up the Nextcloud services the user chooses, after signing in in the
     * browser, or with @p signIn when given, such as from Online Accounts.
     */
    void addNextcloudServices(const NextcloudSignIn::Credentials *signIn);
    /**
     * Offers the Nextcloud and ownCloud accounts in KDE Online Accounts (#455),
     * once the user opted in, then sets up the services chosen for one.
     */
    void addOnlineAccount();
    /** Creates a DAV account for @p credentials' server, after storing the app password where the DAV resource reads it. */
    void addNextcloudDavAccount(const NextcloudSignIn::Credentials &credentials, bool calendar, bool contacts);
    /** Hands the new DAV account @p identifier its server and user, retrying while it starts, then syncs it. */
    void configureNextcloudDav(const QString &identifier, const QString &name, const QString &user, const QStringList &remoteUrls, int attempt);
    /** Creates the Nextcloud Notes or Deck resource for @p service and hands the account to it. */
    void createNextcloudServiceAccount(NextcloudSignIn::Service service, const QUrl &server, const QString &user, const QString &password);
    /** Gives the Notes or Deck resource @p identifier the account over D-Bus, retrying while it starts. */
    void sendNextcloudServiceAccount(NextcloudSignIn::Service service,
                                     const QString &identifier,
                                     const QUrl &server,
                                     const QString &user,
                                     const QString &password,
                                     int attempt);
    /** Creates the Nextcloud News resource and hands the account to it. */
    void createNextcloudNewsAccount(const QUrl &server, const QString &user, const QString &password);
    void editNextcloudNewsAccount(const Akonadi::AgentInstance &instance);
    /** Calls the resource's configureAccount, retrying while a new resource starts. */
    void sendNextcloudNewsAccount(const QString &identifier, const QUrl &server, const QString &user, const QString &password, int attempt);
    void updateAccountColor(const QString &identifier);
    /** Reads how many changes each account still has to send, and the conflicts it had. */
    void updatePendingChanges();
    void updateConflictMessage();
    /** Hides the current conflicts of the account the conflict message is about, until new ones come. */
    void dismissConflicts();

    FeatureRegistry *const mFeatures;
    AccountListModel *const mModel;
    QSortFilterProxyModel *const mSortedModel;
    QTreeView *const mView;
    QLabel *const mEmptyLabel;
    KMessageWidget *const mOfflineLimitMessage;
    QAction *const mKeepEverythingAction;
    KMessageWidget *const mConflictMessage;
    QAction *const mDismissConflictsAction;
    QAction *const mSyncAction;
    QAction *const mToggleOnlineAction;
    QAction *const mSignInAction;
    QToolButton *const mSignInButton;
    QAction *const mConfigureAction;
    QAction *const mRenameAction;
    QAction *const mRemoveAction;
    QAction *const mColorAction;
    AccountColors *const mColors;
    QPointer<AccountSyncTracker> mSyncTracker;
    /** The account mOfflineLimitMessage is about. */
    QString mOfflineLimitAccount;
    /** The account mConflictMessage is about. */
    QString mConflictAccount;
};
} // namespace KMail
