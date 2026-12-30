/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <KSharedConfig>

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

namespace KMail
{
/**
 * What each account is doing with its server (#458): whether it syncs now and
 * how far it got, whether its server refused its sign-in, and when it last
 * finished syncing without an error. The last of these is kept in the app's
 * configuration, keyed by the account's Akonadi resource identifier, so it is
 * shown after a restart and while offline. It holds plain state; an
 * AccountSyncMonitor feeds it from Akonadi, and tests feed it directly.
 */
class AccountSyncTracker : public QObject
{
    Q_OBJECT
public:
    /** The account's state, as Akonadi::AgentInstance::Status reports it. */
    enum class Status {
        Idle,
        Running,
        Broken,
        NotConfigured,
    };

    struct Account {
        QString identifier;
        QString name;
        Status status = Status::Idle;
        /** How far the current sync is, in percent, or -1 when unknown or not syncing. */
        int progress = -1;
        /** What the account last said it is doing, or its problem. */
        QString message;
        /** Whether its server refused its sign-in, until it syncs again without an error. */
        bool signInNeeded = false;
        /** The message that refused the sign-in. */
        QString signInMessage;
        /** When it last finished syncing without an error, or invalid when not known. */
        QDateTime lastSynced;

        [[nodiscard]] bool syncing() const
        {
            return status == Status::Running;
        }
    };

    /** The configuration group of the last successful syncs, one entry per resource identifier. */
    static constexpr const char *configGroupName = "AccountLastSynced";

    /** Reads and keeps the last successful syncs in @p config. */
    explicit AccountSyncTracker(KSharedConfig::Ptr config, QObject *parent = nullptr);
    ~AccountSyncTracker() override;

    /**
     * Records the account's state. A sync that ends, Running then Idle while
     * the account is online, with no error reported since it started, is a
     * successful sync at @p now: it is saved, and a refused sign-in is
     * cleared. A Broken state whose message is a refused sign-in marks the
     * account as needing to sign in.
     */
    void update(const QString &identifier,
                const QString &name,
                Status status,
                const QString &message,
                int progress,
                bool online,
                const QDateTime &now = QDateTime::currentDateTimeUtc());
    /** Records an error the account reported; the current sync is then not a successful one. */
    void reportError(const QString &identifier, const QString &name, const QString &message);
    /** Forgets the account, including its last successful sync. */
    void remove(const QString &identifier);

    [[nodiscard]] bool contains(const QString &identifier) const;
    /** Returns the account, or an Account with only its last successful sync when it is not tracked. */
    [[nodiscard]] Account account(const QString &identifier) const;
    /** Returns every tracked account, sorted by name. */
    [[nodiscard]] QList<Account> accounts() const;
    [[nodiscard]] QList<Account> syncingAccounts() const;
    [[nodiscard]] QList<Account> signInAccounts() const;
    [[nodiscard]] QDateTime lastSynced(const QString &identifier) const;

    /**
     * Returns one line per tracked account with a known last sync, sorted by
     * name, such as "Work: Last synced 10:42", or an empty string.
     */
    [[nodiscard]] QString lastSyncedDetails(const QDateTime &now = QDateTime::currentDateTime()) const;

    /**
     * Returns whether @p message says the server refused the account's
     * sign-in, such as a wrong password or an expired authorization. Akonadi
     * resources report problems only as text, so this looks for the words
     * they use.
     */
    [[nodiscard]] static bool isSignInFailure(const QString &message);

    /** Returns "Last synced 10:42", "Last synced yesterday at 10:42", or "Last synced" with the date, in local time. */
    [[nodiscard]] static QString lastSyncedText(const QDateTime &when, const QDateTime &now = QDateTime::currentDateTime());
    /** Returns the time when @p when is today, "Yesterday, 10:42", or the date; an empty string when it is invalid. */
    [[nodiscard]] static QString syncedWhenText(const QDateTime &when, const QDateTime &now = QDateTime::currentDateTime());
    /** Returns how far @p account's sync is, such as "45%, Fetching mail", or what it does when the percentage is unknown. */
    [[nodiscard]] static QString progressText(const Account &account);

Q_SIGNALS:
    /** The account @p identifier changed, or was removed. */
    void changed(const QString &identifier);

private:
    Account &entry(const QString &identifier, const QString &name);
    void saveLastSynced(const QString &identifier, const QDateTime &when);

    KSharedConfig::Ptr mConfig;
    QHash<QString, Account> mAccounts;
    /** Accounts that reported an error since their current sync started. */
    QHash<QString, bool> mFailedSinceStart;
};
} // namespace KMail
