/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <QList>
#include <QObject>
#include <QString>

#include <memory>
#include <optional>

class QItemSelectionModel;
class QModelIndex;
class QWidget;

namespace Akonadi
{
class MessageStatus;
}
namespace KMime
{
class Message;
}

namespace KMail
{
/**
 * What the main window asks of a message list (#401).
 *
 * Mail has two message lists, shown one at a time: the Opus MC list and the
 * Classic list, the inherited messagelib one. Both implement this interface,
 * so menus, shortcuts, toolbars, commands, and the preview are written once
 * and work with either. See "Opus MC and Classic versions" in the design.
 *
 * The interface uses its own types rather than messagelib's, so an
 * implementation need not be built on messagelib's list. Features only the
 * Classic list has, such as its tabs, themes, and aggregations, stay on the
 * Classic implementation. Search, the status filters, and the filter tabs go
 * through the search row each list provides.
 */
class MessageListView : public QObject
{
    Q_OBJECT
public:
    /** Which messages navigation stops at. */
    enum class Messages {
        Any,
        UnreadOnly,
    };

    /** What happens to the current selection when navigation selects a message. */
    enum class ExistingSelection {
        Clear,
        Expand,
        GrowOrShrink,
    };

    /** Which message is selected when a folder opens. */
    enum class PreSelection {
        None,
        LastSelected,
        FirstUnreadCentered,
        NewestCentered,
        OldestCentered,
    };

    /**
     * Messages kept together while a command works on them, such as a move or
     * delete, even as the list changes. noMessageSet means there were none.
     */
    using MessageSet = qint64;
    static constexpr MessageSet noMessageSet = -1;

    struct SelectionStats {
        Akonadi::Item::List selected;
        /** The selected messages that are not hidden in a collapsed thread. */
        Akonadi::Item::List selectedVisible;
        bool allInOneThread = false;
    };

    /** One term of the list's search, such as from:anna, larger:2M, or is:unread. */
    struct SearchTerm {
        enum class Kind {
            /** Words to find anywhere in the message. */
            Text,
            To,
            Cc,
            Bcc,
            From,
            Subject,
            Body,
            Date,
            Size,
            Larger,
            Smaller,
            OlderThan,
            NewerThan,
            /** A tag, by name. */
            Category,
            HasAttachment,
            HasInvitation,
            IsImportant,
            IsRead,
            IsUnread,
            IsIgnored,
            IsHam,
            IsSpam,
            IsWatched,
            IsReplied,
            IsForwarded,
            IsEncrypted,
            IsQueued,
            IsSent,
            IsDeleted,
            IsToAct,
        };
        Kind kind = Kind::Text;
        /** What the term looks for, as typed; empty for the has: and is: terms. */
        QString argument;

        [[nodiscard]] bool operator==(const SearchTerm &other) const = default;
    };

    using QObject::QObject;
    ~MessageListView() override;

    /** The widget that shows the list. */
    [[nodiscard]] virtual QWidget *widget() const = 0;

    // Folder
    [[nodiscard]] virtual Akonadi::Collection currentFolder() const = 0;
    virtual void setCurrentFolder(const Akonadi::Collection &folder, const QModelIndex &folderIndex, PreSelection preSelection) = 0;
    /** Lets go of the shown folder's messages, as when the folder is removed. */
    virtual void resetModelStorage() = 0;
    /** Applies changed list settings. */
    virtual void reloadGlobalConfiguration() = 0;
    /** Remembers the selected message for when the folder is opened again. */
    virtual void saveCurrentSelection() = 0;

    // Current message and selection
    [[nodiscard]] virtual Akonadi::Item currentItem() const = 0;
    [[nodiscard]] virtual std::shared_ptr<KMime::Message> currentMessage() const = 0;
    [[nodiscard]] virtual Akonadi::Item::List selectedItems(bool includeCollapsedChildren = true) const = 0;
    /** The identifiers of selectedItems(), for commands that fetch the messages themselves. */
    [[nodiscard]] virtual QList<Akonadi::Item::Id> selectedItemIds(bool includeCollapsedChildren = true) const = 0;
    [[nodiscard]] virtual Akonadi::Item::List currentThreadItems() const = 0;
    /** Returns nothing when the list cannot report a selection; empty lists when nothing is selected. */
    [[nodiscard]] virtual std::optional<SelectionStats> selectionStats(bool includeCollapsedChildren = true) const = 0;
    /** The selection model of the messages, for Akonadi's standard actions. */
    [[nodiscard]] virtual QItemSelectionModel *itemSelectionModel() const = 0;
    virtual void selectAll() = 0;
    /** Selects the visible messages that are not selected and deselects the others. */
    virtual void invertSelection() = 0;
    /** Selects every message with the current message's subject, ignoring reply and forward prefixes. */
    virtual void selectSimilar() = 0;
    /**
     * Selects exactly the messages @p ids the list shows, as the user would,
     * and makes @p current the current one, selected only if it is among
     * @p ids and announced with messageSelected() either way, so the preview
     * shows it; closed threads open where a requested message is not the one
     * their row shows. Without @p current (-1), the first one found is
     * current. With @p requireAll it changes nothing and returns false while
     * any of them is not in the list yet, as while a folder loads; without,
     * it selects those it finds and returns false only if it finds none.
     */
    virtual bool selectItems(const QList<Akonadi::Item::Id> &ids, Akonadi::Item::Id current, bool requireAll) = 0;
    [[nodiscard]] virtual bool isThreaded() const = 0;

    // Message sets
    [[nodiscard]] virtual MessageSet selectionAsMessageSet(bool includeCollapsedChildren = true) const = 0;
    [[nodiscard]] virtual MessageSet currentThreadAsMessageSet() const = 0;
    [[nodiscard]] virtual Akonadi::Item::List itemsOf(MessageSet set) const = 0;
    /** Shows or stops showing the set's messages as about to be removed. */
    virtual void markAboutToBeRemoved(MessageSet set, bool mark) = 0;
    virtual void deleteMessageSet(MessageSet set) = 0;

    // Navigation
    virtual bool selectNext(Messages messages, ExistingSelection existing, bool centerItem, bool loop) = 0;
    virtual bool selectPrevious(Messages messages, ExistingSelection existing, bool centerItem, bool loop) = 0;
    virtual bool focusNext(Messages messages, bool centerItem, bool loop) = 0;
    virtual bool focusPrevious(Messages messages, bool centerItem, bool loop) = 0;
    virtual void selectFocused(bool centerItem) = 0;
    virtual bool selectFirst(Messages messages, bool centerItem) = 0;
    virtual bool selectLast(Messages messages, bool centerItem) = 0;
    virtual void focusView() = 0;

    // Threads
    virtual void setCurrentThreadExpanded(bool expand) = 0;
    virtual void setAllThreadsExpanded(bool expand) = 0;
    /** Selects every message of the current thread. */
    virtual void selectCurrentThread() = 0;
    /** Selects the first message of the next (or previous) thread; in a flat list, the next message. */
    virtual void selectAdjacentThread(bool forward) = 0;

    // Search
    virtual void focusSearch(const QString &selectedText = QString()) = 0;
    [[nodiscard]] virtual bool searchHasFocus() const = 0;
    /** The terms of the current search, in the order typed, for a full search to start from. */
    [[nodiscard]] virtual QList<SearchTerm> searchTerms() const = 0;
    /** Sets the hint the empty search field shows. */
    virtual void setSearchPlaceholder(const QString &text) = 0;
    /**
     * The search row of the shown messages, which the status filters, the
     * search field, and the filter tabs work on, or nullptr. It may sit in a
     * toolbar rather than in the list.
     */
    [[nodiscard]] virtual QWidget *searchRow() const = 0;
    /** Every search row the list has, such as one per Classic tab, searchRow() included. */
    [[nodiscard]] virtual QList<QWidget *> searchRows() const = 0;

    // Filters
    /** Rebuilds the list's status and tag filter choices, as after its settings change. */
    virtual void reloadStatusFilters() = 0;
    /** Rebuilds the tag filter choices after a tag is added. */
    virtual void reloadTags() = 0;

Q_SIGNALS:
    void messageSelected(const Akonadi::Item &item);
    void messageActivated(const Akonadi::Item &item);
    void selectionChanged();
    void messageExpanded(const Akonadi::Item &item);
    void messageCollapsed(const Akonadi::Item &item);
    void messageStatusChangeRequest(const Akonadi::Item &item, const Akonadi::MessageStatus &set, const Akonadi::MessageStatus &clear);
    void statusMessage(const QString &message);
    /** The shown folder changed, also by switching the Classic list's tabs. */
    void currentFolderChanged();
    /** The list gave up keyboard focus, as with Escape in its search field. */
    void focusLeft();
    /** searchRow() may be another row now, as when the Classic list shows another tab. */
    void searchRowChanged();
};
}
