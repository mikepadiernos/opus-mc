/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagelistview.h"
#include "opusmessagelistsettings.h"

#include <KSharedConfig>

#include <QHash>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QTimer>

#include <functional>

class QAbstractItemModel;
class QAbstractProxyModel;
class QLineEdit;

namespace MessageList
{
class MessageModel;
namespace Core
{
class QuickSearchLine;
}
}

namespace KMail
{
class OpusMessageModel;
class OpusMessageTree;

/**
 * The Opus MC message list (#401): messagelib's public threaded
 * MessageList::MessageModel over Akonadi, with Opus MC's own rows and view,
 * behind the MessageListView interface.
 *
 * It shows the folder chosen with setCurrentFolder() from the entity tree
 * model it is given, the same one the Classic list shows. Threads take one
 * row showing their latest message, with a badge counting their messages;
 * rows sort by date and sit under date groups. How each folder is shown is
 * kept per folder (OpusMessageListFolderSettings).
 *
 * Above the rows is messagelib's own search row (MessageList::Core::
 * QuickSearchLine), as on each Classic tab, so the Search and Status filters
 * toolbars, the filter tabs, and Lock Search work on it unchanged. The list
 * filters its rows by the row's search and status filters
 * (MessageSearchFilter), from the headers it already has, and clears them
 * when another folder is shown unless the search is locked.
 *
 * Where the interface asks for something this list does not have yet, it
 * does the closest thing:
 * - Search: no full-text search, so body: finds nothing more than the other
 *   words do; saved filters cannot be saved or applied (messagelib keeps them
 *   in a type it does not export), which the status bar says; no tag filter.
 * - currentFolderChanged() and searchRowChanged(): the list has no tabs, so
 *   the folder and the search row change only when the main window asks.
 * - messageStatusChangeRequest(): rows have no clickable status marks yet.
 * - selectedItems(false) and the item roles of a closed thread's row give the
 *   message the row shows, its latest, where the Classic list gives the
 *   thread's first message.
 *
 * Like the Classic list, it keeps working when its widget is destroyed first:
 * calls that need the view do nothing and return empty results.
 */
class OpusMessageList final : public MessageListView
{
    Q_OBJECT
public:
    /**
     * Shows folders of @p entityTreeModel, keeping per-folder settings in
     * @p config (the app's configuration when null). The list's widget, the
     * search row above the rows, is created as a child of @p parentWidget;
     * without one the caller owns it.
     */
    OpusMessageList(QAbstractItemModel *entityTreeModel, KSharedConfig::Ptr config, QWidget *parentWidget = nullptr, QObject *parent = nullptr);
    ~OpusMessageList() override;

    [[nodiscard]] OpusMessageModel *model() const;
    [[nodiscard]] OpusMessageTree *tree() const;

    /** Prepares an item filter (setItemFilter()) for the folder about to be shown. */
    using ItemFilterForFolder = std::function<void(QAbstractProxyModel *filter, const Akonadi::Collection &folder)>;
    /**
     * Leaves out the messages @p filter, a proxy the list puts over its entity
     * tree model, does not accept, before messagelib threads them, as the
     * Classic list's storage does with the main window's snooze filter.
     * @p forFolder prepares it for each folder shown, such as to show snoozed
     * messages in the Snoozed folder. The list takes @p filter. Call before
     * showing a folder.
     */
    void setItemFilter(QAbstractProxyModel *filter, ItemFilterForFolder forFolder);
    /** The search field of the list's search row. */
    [[nodiscard]] QLineEdit *searchField() const;
    /** Filters the rows by the search row now, rather than once typing pauses. */
    void applySearch();

    /** How the current folder is shown. */
    [[nodiscard]] OpusMessageListFolderSettings folderSettings() const;
    /** Shows the current folder with @p settings and keeps them for it. */
    void setFolderSettings(const OpusMessageListFolderSettings &settings);

    [[nodiscard]] QWidget *widget() const override;

    [[nodiscard]] Akonadi::Collection currentFolder() const override;
    void setCurrentFolder(const Akonadi::Collection &folder, const QModelIndex &folderIndex, PreSelection preSelection) override;
    void resetModelStorage() override;
    void reloadGlobalConfiguration() override;
    void saveCurrentSelection() override;

    [[nodiscard]] Akonadi::Item currentItem() const override;
    [[nodiscard]] std::shared_ptr<KMime::Message> currentMessage() const override;
    [[nodiscard]] Akonadi::Item::List selectedItems(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] QList<Akonadi::Item::Id> selectedItemIds(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] Akonadi::Item::List currentThreadItems() const override;
    [[nodiscard]] std::optional<SelectionStats> selectionStats(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] QItemSelectionModel *itemSelectionModel() const override;
    void selectAll() override;
    void invertSelection() override;
    void selectSimilar() override;
    bool selectItems(const QList<Akonadi::Item::Id> &ids, Akonadi::Item::Id current, bool requireAll) override;
    [[nodiscard]] bool isThreaded() const override;

    [[nodiscard]] MessageSet selectionAsMessageSet(bool includeCollapsedChildren = true) const override;
    [[nodiscard]] MessageSet currentThreadAsMessageSet() const override;
    [[nodiscard]] Akonadi::Item::List itemsOf(MessageSet set) const override;
    void markAboutToBeRemoved(MessageSet set, bool mark) override;
    void deleteMessageSet(MessageSet set) override;

    bool selectNext(Messages messages, ExistingSelection existing, bool centerItem, bool loop) override;
    bool selectPrevious(Messages messages, ExistingSelection existing, bool centerItem, bool loop) override;
    bool focusNext(Messages messages, bool centerItem, bool loop) override;
    bool focusPrevious(Messages messages, bool centerItem, bool loop) override;
    void selectFocused(bool centerItem) override;
    bool selectFirst(Messages messages, bool centerItem) override;
    bool selectLast(Messages messages, bool centerItem) override;
    void focusView() override;

    void setCurrentThreadExpanded(bool expand) override;
    void setAllThreadsExpanded(bool expand) override;
    void selectCurrentThread() override;
    void selectAdjacentThread(bool forward) override;

    void focusSearch(const QString &selectedText = QString()) override;
    [[nodiscard]] bool searchHasFocus() const override;
    [[nodiscard]] QList<SearchTerm> searchTerms() const override;
    void setSearchPlaceholder(const QString &text) override;
    [[nodiscard]] QWidget *searchRow() const override;
    [[nodiscard]] QList<QWidget *> searchRows() const override;

    void reloadStatusFilters() override;
    void reloadTags() override;

private:
    void applyFolderSettings();
    void showFolder(const QModelIndex &entityIndex);
    void applyPreSelection();
    void viewSelectionChanged();
    /** Announces the current row's message with messageSelected() when it is selected and has changed. */
    void announceCurrent();
    void modelWasReset();
    /** Clears the search row for a newly shown folder unless the search is locked, as the Classic list does. */
    void resetSearchForFolder();

    /** The next row after (or before) @p from that @p messages allows, or an invalid index. */
    [[nodiscard]] QModelIndex step(const QModelIndex &from, Messages messages, bool forward, bool loop) const;
    [[nodiscard]] QModelIndex firstOrLast(Messages messages, bool first) const;
    /** The row standing for @p row's message, opening its thread when the thread's row shows another message. */
    QModelIndex reveal(const QModelIndex &row);
    /** Makes @p target current; selects as @p existing says, or not at all without it. */
    void moveTo(const QModelIndex &target, std::optional<ExistingSelection> existing, bool centerItem);
    bool navigate(Messages messages, bool forward, std::optional<ExistingSelection> existing, bool centerItem, bool loop);
    [[nodiscard]] MessageSet keep(const Akonadi::Item::List &items) const;

    QPointer<QAbstractItemModel> mEntityTreeModel;
    QPointer<QAbstractProxyModel> mItemFilter;
    ItemFilterForFolder mItemFilterForFolder;
    KSharedConfig::Ptr mConfig;
    QItemSelectionModel *mFolderSelection = nullptr;
    MessageList::MessageModel *mMessages = nullptr;
    OpusMessageModel *mModel = nullptr;
    QPointer<QWidget> mBox;
    QPointer<MessageList::Core::QuickSearchLine> mSearchRow;
    QPointer<OpusMessageTree> mTree;
    QTimer mSearchTimer;

    Akonadi::Collection mFolder;
    QPersistentModelIndex mFolderIndex;
    OpusMessageListFolderSettings mSettings;
    std::optional<PreSelection> mPendingPreSelection;
    Akonadi::Item::Id mLastSelectedInFolder = -1;
    QTimer mPreSelectionTimer;
    bool mPreSelecting = false;
    /** The message last announced with messageSelected(), or -1. */
    Akonadi::Item::Id mAnnouncedItem = -1;

    mutable QHash<MessageSet, Akonadi::Item::List> mMessageSets;
    mutable MessageSet mNextMessageSet = 1;
};
}
