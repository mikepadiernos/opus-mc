/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QDialog>

class KMessageWidget;
class QAction;
class QLabel;
class QSortFilterProxyModel;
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
class FeatureRegistry;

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
    void openSettings(const Akonadi::AgentInstance &instance);
    void addOtherAccount();
    void removeCurrentAccount();
    /** Asks for a Nextcloud News account, then creates the resource and hands the account to it. */
    void addNextcloudNewsAccount();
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
    QAction *const mConfigureAction;
    QAction *const mRemoveAction;
    QAction *const mColorAction;
    AccountColors *const mColors;
    /** The account mOfflineLimitMessage is about. */
    QString mOfflineLimitAccount;
    /** The account mConflictMessage is about. */
    QString mConflictAccount;
};
} // namespace KMail
