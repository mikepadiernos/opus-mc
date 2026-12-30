/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "conflictreport.h"
#include "widgets/maintoolbaractions.h"

#include <QAbstractTableModel>
#include <QColor>
#include <QDateTime>
#include <QHash>
#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>

namespace KMail
{
/** What the Accounts window shows for one account: an Akonadi resource. */
struct AccountRecord {
    enum class Status {
        Ready,
        Syncing,
        NeedsAttention,
        NotSetUp,
    };

    QString identifier;
    QString name;
    /** The kind of account, such as "IMAP Email Server". */
    QString typeName;
    QIcon icon;
    /** The content types the account's resource type declares. */
    QStringList mimeTypes;
    Status status = Status::Ready;
    /** How far the account's sync is, in percent, while it syncs; -1 when unknown. */
    int progress = -1;
    /** Whether its server refused its sign-in, until it syncs again. */
    bool signInNeeded = false;
    bool online = true;
    /** Whether the account has a settings dialog; resource types with NoConfig have none. */
    bool configurable = true;
    /** Whether the app needs the account to work, such as Local Folders with the outbox; it cannot be removed. */
    bool essential = false;
    QString statusMessage;
};

/**
 * The account list of the Accounts window (docs/development/feature-services.md
 * #global-account-manager): one row per account, with the areas it serves and
 * its state. It holds plain records, so it reads no backend itself and opening
 * the window starts nothing.
 */
class AccountListModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    using Feature = MainToolBarActions::Feature;

    /** What can be done with an account from the Accounts window. */
    enum class Action {
        Sync = 0x1,
        ToggleOnline = 0x2,
        Configure = 0x4,
        Remove = 0x8,
        Rename = 0x10,
    };
    Q_DECLARE_FLAGS(Actions, Action)

    enum Column {
        NameColumn,
        AreasColumn,
        StateColumn,
        LastSyncedColumn,
        ColumnCount,
    };

    enum Role {
        IdentifierRole = Qt::UserRole + 1,
        /** The areas as a list of Feature values. */
        AreasRole,
        /** What the account does not keep offline, or an empty string. */
        OfflineLimitRole,
        /** The account's color (QColor), invalid for none. */
        AccountColorRole,
        /** How many changes made on this computer wait to be sent (qint64). */
        PendingChangesRole,
        /** How many conflicts the account had that were not dismissed (int). */
        ConflictsRole,
        /** When the account last synced without an error (QDateTime), invalid when not known. */
        LastSyncedRole,
        /** What the columns sort by: their text, and the time in Last Synced. */
        SortRole,
    };

    /** Returns the areas, in toolbar order, that content of @p mimeTypes belongs to. */
    [[nodiscard]] static QList<Feature> areasFor(const QStringList &mimeTypes);

    /**
     * Returns whether an agent type with @p capabilities and @p mimeTypes is an
     * account: a resource that is not virtual and serves at least one area.
     */
    [[nodiscard]] static bool isAccount(const QStringList &capabilities, const QStringList &mimeTypes);

    /** Returns the state shown for @p record; a refused sign-in and other problems come before being offline. */
    [[nodiscard]] static QString stateText(const AccountRecord &record);

    /**
     * Returns the sentence that explains a calendar account's limited offline
     * copy: events starting from @p count days ("D"), months ("M"), or years
     * ("Y") ago, as @p unit says. Returns an empty string when there is no
     * such limit.
     */
    [[nodiscard]] static QString eventRangeText(int count, const QString &unit);

    /**
     * Returns the actions that apply to @p record: syncing needs an account
     * that is set up and online, going online or offline needs one that is
     * set up, settings need a settings dialog, and any account but an
     * essential one can be removed.
     */
    [[nodiscard]] static Actions availableActions(const AccountRecord &record);

    /** Returns the sentence that asks to confirm removing @p record. */
    [[nodiscard]] static QString removalQuestion(const AccountRecord &record);

    /** Returns "Work Offline" or "Work Online", whichever switches @p record. */
    [[nodiscard]] static QString toggleOnlineText(const AccountRecord &record);

    explicit AccountListModel(QObject *parent = nullptr);
    ~AccountListModel() override;

    void setAccounts(const QList<AccountRecord> &accounts);

    /** Updates the row for @p record's account, adding it when it is new. */
    void updateAccount(const AccountRecord &record);
    void removeAccount(const QString &identifier);

    /** Marks areas that are turned off or unavailable; their accounts stay listed. */
    void setInactiveAreas(const QList<Feature> &areas);

    /**
     * Records what the account with @p identifier does not keep offline, as a
     * sentence, or clears it with an empty string. It survives updates of
     * the account's other details.
     */
    void setOfflineLimit(const QString &identifier, const QString &limit);
    [[nodiscard]] QString offlineLimit(const QString &identifier) const;

    /** Records the color of the account @p identifier; an invalid color clears it. */
    void setAccountColor(const QString &identifier, const QColor &color);

    /** Records how many changes the account @p identifier still has to send. */
    void setPendingChanges(const QString &identifier, qint64 count);

    /** Records when the account @p identifier last synced without an error; invalid clears it. */
    void setLastSynced(const QString &identifier, const QDateTime &when);

    /** Returns the words that say @p count changes are waiting, or an empty string for none. */
    [[nodiscard]] static QString pendingChangesText(qint64 count);

    /** Records the conflicts of the account @p identifier that were not dismissed. */
    void setConflicts(const QString &identifier, const QList<ConflictReport::Conflict> &conflicts);
    [[nodiscard]] QList<ConflictReport::Conflict> conflicts(const QString &identifier) const;

    /** Returns the words that say the account had @p count conflicts, or an empty string for none. */
    [[nodiscard]] static QString conflictsText(qsizetype count);

    /**
     * Returns the sentence that reports @p conflicts: which items changed on
     * this computer and on the server, and that the server's versions are shown
     * with the local ones kept as copies, or not kept.
     */
    [[nodiscard]] static QString conflictsReport(const QList<ConflictReport::Conflict> &conflicts);

    /** Returns the account in @p row, which must be valid. */
    [[nodiscard]] const AccountRecord &accountAt(int row) const;

    /** Returns the row of the account with @p identifier, or -1. */
    [[nodiscard]] int rowOf(const QString &identifier) const;

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] int columnCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

private:
    [[nodiscard]] QString areasText(const QList<Feature> &areas) const;

    QList<AccountRecord> mAccounts;
    QList<Feature> mInactiveAreas;
    QHash<QString, QString> mOfflineLimits;
    QHash<QString, QColor> mColors;
    QHash<QString, qint64> mPendingChanges;
    QHash<QString, QList<ConflictReport::Conflict>> mConflicts;
    QHash<QString, QDateTime> mLastSynced;
};
} // namespace KMail

Q_DECLARE_OPERATORS_FOR_FLAGS(KMail::AccountListModel::Actions)
