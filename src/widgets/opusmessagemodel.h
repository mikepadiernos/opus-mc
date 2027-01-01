/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagelistsearch.h"

#include <Akonadi/Item>

#include <QDateTime>
#include <QSet>
#include <QSortFilterProxyModel>
#include <QTimer>

namespace KMail
{
/**
 * The rows of the Opus MC message list (#401), over messagelib's threaded
 * MessageList::MessageModel or any tree whose rows answer Akonadi's item role.
 *
 * Each top-level row is a thread, or a message on its own, and sorts by the
 * thread's latest message; replies sort by their own date, in the same order.
 * While a thread is closed its row stands for its latest message: the item
 * roles (Akonadi::EntityTreeModel::ItemRole and ItemIdRole) answer that
 * message, so the preview, the commands, and Akonadi's actions act on what the
 * row shows. Each row of an open thread stands for its own message, which
 * MessageItemRole always answers. The view says which threads are open with
 * setThreadOpen().
 *
 * Rows are grouped by date. Group headers are not rows: a top-level row says
 * whether it starts a group, and the list draws the header above it, so
 * selection and navigation never stop at a header.
 *
 * A search filter (setSearchFilter()) hides the messages it does not match;
 * a thread keeps the messages above a match, so it stays a thread. The
 * message setKeptVisible() names stays whatever the filter, as the current
 * message does while filtered, so a message read under the Unread filter does
 * not vanish while it is shown; it goes once another message is kept.
 */
class OpusMessageModel : public QSortFilterProxyModel
{
    Q_OBJECT
public:
    enum Role {
        /** The row's own message, an Akonadi::Item. Akonadi::EntityTreeModel::UserRole and up. */
        MessageItemRole = Qt::UserRole + 500,
        /** The message the row stands for: a closed thread's latest message, else the row's own. */
        ShownItemRole,
        /** The shown message's sender, or its recipients in an outgoing folder. */
        CorrespondentRole,
        /** The shown message's subject. */
        SubjectRole,
        /** The shown message's date, a QDateTime. */
        DateRole,
        /** The shown message's date as the row writes it: the time today, else the date. */
        DateTextRole,
        /** Whether the shown message, or any message of a closed thread, is unread. */
        UnreadRole,
        /** Whether the shown message, or any message of a closed thread, is flagged. */
        ImportantRole,
        /** Whether the shown message, or any message of a closed thread, has attachments. */
        AttachmentRole,
        /** The number of messages in the row's thread from this row down, itself included. */
        ThreadSizeRole,
        /** How many of those are unread. */
        ThreadUnreadRole,
        /** Whether the row has replies below it and they are shown. */
        ThreadOpenRole,
        /** A top-level row's DateGroup, as an int, by its thread's latest message. */
        DateGroupRole,
        /** The name of a top-level row's date group, such as "Today". */
        DateGroupNameRole,
        /** Whether a top-level row is the first of its date group while groups are shown. */
        StartsDateGroupRole,
        /** Whether the row's message is about to be removed; such rows are dimmed and cannot be selected. */
        AboutToBeRemovedRole,
    };
    Q_ENUM(Role)

    /** Date groups, newest first. */
    enum class DateGroup {
        Today,
        Yesterday,
        ThisWeek,
        LastWeek,
        ThisMonth,
        Older,
    };
    Q_ENUM(DateGroup)

    explicit OpusMessageModel(QObject *parent = nullptr);
    ~OpusMessageModel() override;

    /**
     * The group of a message from @p date: today (or later, for clocks ahead),
     * yesterday, earlier this week, last week, earlier this month, or older.
     * Weeks start on @p firstDayOfWeek. Earlier groups never overlap later
     * ones, so a list sorted by date has each group in one run.
     */
    [[nodiscard]] static DateGroup dateGroup(const QDate &date, const QDate &today, Qt::DayOfWeek firstDayOfWeek);
    [[nodiscard]] static QString dateGroupName(DateGroup group);
    /** The date of @p item's message, from its Date header; invalid without one. */
    [[nodiscard]] static QDateTime messageDate(const Akonadi::Item &item);
    [[nodiscard]] static bool isUnread(const Akonadi::Item &item);

    /** The day date groups and row dates count from; today when not set. */
    void setToday(const QDate &today);
    [[nodiscard]] QDate today() const;

    void setDateGroupsShown(bool shown);
    [[nodiscard]] bool dateGroupsShown() const;
    /** In an outgoing folder rows show the recipients rather than the sender. */
    void setShowsRecipients(bool recipients);
    [[nodiscard]] bool showsRecipients() const;

    /** Records whether the view shows the replies below @p index. */
    void setThreadOpen(const QModelIndex &index, bool open);
    [[nodiscard]] bool isThreadOpen(const QModelIndex &index) const;

    /** Shows the messages @p ids as about to be removed, or no longer. */
    void setAboutToBeRemoved(const QList<Akonadi::Item::Id> &ids, bool removed);

    /** Shows only the messages @p filter matches, with the messages above them in their threads, and the kept one. */
    void setSearchFilter(const MessageSearchFilter &filter);
    [[nodiscard]] MessageSearchFilter searchFilter() const;
    /** Keeps the message @p id shown whatever the filter, -1 for none; the one kept before goes if the filter hides it. */
    void setKeptVisible(Akonadi::Item::Id id);
    [[nodiscard]] Akonadi::Item::Id keptVisible() const;

    [[nodiscard]] Akonadi::Item ownItem(const QModelIndex &index) const;
    [[nodiscard]] Akonadi::Item shownItem(const QModelIndex &index) const;
    /** The row whose own message is @p id, or an invalid index. */
    [[nodiscard]] QModelIndex indexOf(Akonadi::Item::Id id) const;
    /** The top-level row of the thread @p index belongs to. */
    [[nodiscard]] static QModelIndex topOf(const QModelIndex &index);
    /** The row of the latest message from @p index down, @p index included. */
    [[nodiscard]] QModelIndex latestBelow(const QModelIndex &index) const;
    /** The messages from @p index down, @p index first, in row order. */
    [[nodiscard]] Akonadi::Item::List threadItems(const QModelIndex &index) const;
    /**
     * The messages a selected row stands for: with @p includeClosedThread,
     * every message of a closed thread; otherwise the shown message.
     */
    [[nodiscard]] Akonadi::Item::List rowItems(const QModelIndex &index, bool includeClosedThread) const;
    /** Every row, open or not, in the order the list shows them. */
    [[nodiscard]] QModelIndexList rowsInOrder() const;

    void setSourceModel(QAbstractItemModel *sourceModel) override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex &index) const override;
    /**
     * Akonadi's item URLs, as text/uri-list, with each message's folder as the
     * "parent" query item, as the Classic list drags them; a closed thread
     * brings all its messages.
     */
    [[nodiscard]] QMimeData *mimeData(const QModelIndexList &indexes) const override;
    [[nodiscard]] QStringList mimeTypes() const override;
    [[nodiscard]] Qt::DropActions supportedDragActions() const override;

protected:
    [[nodiscard]] bool lessThan(const QModelIndex &sourceLeft, const QModelIndex &sourceRight) const override;
    [[nodiscard]] bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    [[nodiscard]] qint64 sortKey(const QModelIndex &sourceIndex) const;
    [[nodiscard]] qint64 latestSecsBelow(const QModelIndex &sourceIndex) const;
    [[nodiscard]] bool showsLatest(const QModelIndex &index) const;
    [[nodiscard]] QString correspondent(const Akonadi::Item &item) const;
    [[nodiscard]] QString accessibleText(const QModelIndex &index) const;
    [[nodiscard]] int dateGroupOf(const QModelIndex &index) const;
    [[nodiscard]] bool startsDateGroup(const QModelIndex &index) const;
    void scheduleResort(const QModelIndex &sourceParent);
    void notifyThreadRow(const QModelIndex &topLeft);

    QList<QMetaObject::Connection> mSourceConnections;
    QSet<Akonadi::Item::Id> mOpenThreads;
    QSet<Akonadi::Item::Id> mAboutToBeRemoved;
    MessageSearchFilter mSearchFilter;
    Akonadi::Item::Id mKeptVisible = -1;
    QTimer mRefilterTimer;
    QTimer mResortTimer;
    QDate mToday;
    bool mDateGroups = true;
    bool mShowsRecipients = false;
};
}
