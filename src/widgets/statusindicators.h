/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QWidget>

class QMenu;
class QToolButton;

namespace KMail
{
/**
 * Status bar items (roadmap M07 item 9, #320), each shown only while it
 * applies: the connection while the app works offline or has no network,
 * accounts that need attention (#339), accounts whose sign-in was refused,
 * accounts syncing now, changes waiting to sync, mail waiting in the outbox,
 * failed or running operations, and the keys typed so far of a shortcut made
 * of several keys (#458). Each is a button with text as well as an icon. It
 * holds plain state, so tests set it directly; the main window feeds it.
 */
class StatusIndicators : public QWidget
{
    Q_OBJECT
public:
    enum class Connection {
        Online,
        /** The app is set to work offline. */
        WorkingOffline,
        /** The system has no network connection. */
        NoNetwork,
    };

    /** An account whose server refused its sign-in. */
    struct SignIn {
        QString identifier;
        QString name;
        QString message;
    };

    /** An account syncing now. */
    struct Syncing {
        QString name;
        /** Percent, or -1 when unknown. */
        int progress = -1;
        /** How far it is and what it does, such as "45%, Fetching mail". */
        QString details;
    };

    explicit StatusIndicators(QWidget *parent = nullptr);
    ~StatusIndicators() override;

    void setConnection(Connection connection);
    [[nodiscard]] Connection connection() const;
    /**
     * Sets how many accounts need attention, such as one whose server refuses
     * its password; @p details names them for the tooltip.
     */
    void setAttention(int accounts, const QString &details);
    /** Sets how many changes made on this computer still wait to be sent to their accounts. */
    void setPendingChanges(qint64 count);
    /** Sets how many messages wait in the outbox. */
    void setOutboxCount(qint64 count);
    void setOperationCounts(int running, int failed);
    /** Sets the accounts whose sign-in was refused; Sign In shows while there are any. */
    void setSignIn(const QList<SignIn> &accounts);
    /** Sets the accounts syncing now; their item shows while there are any. */
    void setSyncing(const QList<Syncing> &accounts);
    /**
     * Sets when each account last synced, one line per account, which the
     * connection and syncing items' tooltips add, so it is shown offline.
     */
    void setLastSynced(const QString &details);
    /** Sets the keys typed so far of a shortcut, such as "Ctrl+K"; empty hides them. */
    void setPendingKeys(const QString &keys);

    static constexpr const char *connectionName = "statusConnection";
    static constexpr const char *attentionName = "statusAttention";
    static constexpr const char *pendingName = "statusPendingChanges";
    static constexpr const char *outboxName = "statusOutbox";
    static constexpr const char *operationsName = "statusOperations";
    static constexpr const char *signInName = "statusSignIn";
    static constexpr const char *syncingName = "statusSyncing";
    static constexpr const char *pendingKeysName = "statusPendingKeys";

Q_SIGNALS:
    void goOnlineRequested();
    void accountsRequested();
    void outboxRequested();
    void operationsRequested();
    /** Asks to sign in to the account @p identifier again. */
    void signInRequested(const QString &identifier);

private:
    QToolButton *addButton(const char *name);
    void updateConnectionToolTip();
    void updateSyncingToolTip();

    QToolButton *const mConnection;
    QToolButton *const mAttention;
    QToolButton *const mPending;
    QToolButton *const mOutbox;
    QToolButton *const mOperations;
    QToolButton *const mSignIn;
    QToolButton *const mSyncing;
    QToolButton *const mPendingKeys;
    QMenu *const mSignInMenu;
    Connection mConnectionState = Connection::Online;
    QList<SignIn> mSignInAccounts;
    QString mSyncingDetails;
    QString mLastSynced;
};
} // namespace KMail
