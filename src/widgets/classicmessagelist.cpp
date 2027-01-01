/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "classicmessagelist.h"
#include "messagelistsearch.h"
#include "messagelistselection.h"
#include "searchfieldaction.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/MessageStatus>
#include <KMime/Message>
#include <MessageList/Pane>
#include <MessageList/QuickSearchLine>
#include <MessageList/View>
#include <MessageList/WidgetBase>

#include <QItemSelectionModel>
#include <QSet>
#include <QTreeView>

using namespace KMail;
namespace Core = MessageList::Core;

namespace
{
Core::MessageTypeFilter toCore(MessageListView::Messages messages)
{
    switch (messages) {
    case MessageListView::Messages::Any:
        return Core::MessageTypeAny;
    case MessageListView::Messages::UnreadOnly:
        return Core::MessageTypeUnreadOnly;
    }
    return Core::MessageTypeAny;
}

Core::ExistingSelectionBehaviour toCore(MessageListView::ExistingSelection existing)
{
    switch (existing) {
    case MessageListView::ExistingSelection::Clear:
        return Core::ClearExistingSelection;
    case MessageListView::ExistingSelection::Expand:
        return Core::ExpandExistingSelection;
    case MessageListView::ExistingSelection::GrowOrShrink:
        return Core::GrowOrShrinkExistingSelection;
    }
    return Core::ClearExistingSelection;
}

Core::PreSelectionMode toCore(MessageListView::PreSelection preSelection)
{
    switch (preSelection) {
    case MessageListView::PreSelection::None:
        return Core::PreSelectNone;
    case MessageListView::PreSelection::LastSelected:
        return Core::PreSelectLastSelected;
    case MessageListView::PreSelection::FirstUnreadCentered:
        return Core::PreSelectFirstUnreadCentered;
    case MessageListView::PreSelection::NewestCentered:
        return Core::PreSelectNewestCentered;
    case MessageListView::PreSelection::OldestCentered:
        return Core::PreSelectOldestCentered;
    }
    return Core::PreSelectLastSelected;
}

// messagelib's "no set" is -1, the same as noMessageSet.
static_assert(MessageListView::noMessageSet == -1);

/** Returns the message list view of the folder shown in @p pane, or nullptr. */
QTreeView *messageListView(QTabWidget *pane)
{
    auto widget = pane ? qobject_cast<MessageList::Core::Widget *>(pane->currentWidget()) : nullptr;
    return widget ? widget->view() : nullptr;
}

/** Returns the subject of the message at @p index from the headers the list already loaded. */
QString messageSubject(const QModelIndex &index)
{
    // EntityTreeModel::ItemRole, which message-list rows answer.
    const auto item = index.data(Qt::UserRole + 2).value<Akonadi::Item>();
    if (item.hasPayload<std::shared_ptr<KMime::Message>>()) {
        if (auto subject = item.payload<std::shared_ptr<KMime::Message>>()->subject(KMime::CreatePolicy::DontCreate)) {
            return subject->asUnicodeString();
        }
    }
    return {};
}
}

ClassicMessageList::ClassicMessageList(MessageList::Pane *pane, QObject *parent)
    : MessageListView(parent)
    , mPane(pane)
{
    if (!pane) {
        return;
    }
    connect(pane, &MessageList::Pane::messageSelected, this, &MessageListView::messageSelected);
    connect(pane, &MessageList::Pane::messageActivated, this, &MessageListView::messageActivated);
    connect(pane, &MessageList::Pane::selectionChanged, this, &MessageListView::selectionChanged);
    connect(pane, &MessageList::Pane::messageExpanded, this, &MessageListView::messageExpanded);
    connect(pane, &MessageList::Pane::messageCollapsed, this, &MessageListView::messageCollapsed);
    connect(pane, &MessageList::Pane::messageStatusChangeRequest, this, &MessageListView::messageStatusChangeRequest);
    connect(pane, &MessageList::Pane::statusMessage, this, &MessageListView::statusMessage);
    connect(pane, &MessageList::Pane::currentTabChanged, this, &MessageListView::currentFolderChanged);
    connect(pane, &MessageList::Pane::forceLostFocus, this, &MessageListView::focusLeft);
    // Each tab has its own search row.
    connect(pane, &QTabWidget::currentChanged, this, &MessageListView::searchRowChanged);
}

ClassicMessageList::~ClassicMessageList() = default;

MessageList::Pane *ClassicMessageList::pane() const
{
    return mPane;
}

QWidget *ClassicMessageList::widget() const
{
    return mPane;
}

Akonadi::Collection ClassicMessageList::currentFolder() const
{
    return mPane ? mPane->currentFolder() : Akonadi::Collection();
}

void ClassicMessageList::setCurrentFolder(const Akonadi::Collection &folder, const QModelIndex &folderIndex, PreSelection preSelection)
{
    if (mPane) {
        mPane->setCurrentFolder(folder, folderIndex, toCore(preSelection));
    }
}

void ClassicMessageList::resetModelStorage()
{
    if (mPane) {
        mPane->resetModelStorage();
    }
}

void ClassicMessageList::reloadGlobalConfiguration()
{
    if (mPane) {
        mPane->reloadGlobalConfiguration();
    }
}

void ClassicMessageList::saveCurrentSelection()
{
    if (mPane) {
        mPane->saveCurrentSelection();
    }
}

bool ClassicMessageList::currentIsSelected() const
{
    const QTreeView *view = messageListView(mPane);
    return view && view->selectionModel() && view->selectionModel()->isSelected(view->currentIndex());
}

Akonadi::Item ClassicMessageList::currentItem() const
{
    // messagelib's Pane::currentItem() selects an unselected current message, which would add it to what Delete and
    // Move act on; such a message is read from its row instead.
    if (!mPane) {
        return {};
    }
    if (currentIsSelected()) {
        return mPane->currentItem();
    }
    const QTreeView *view = messageListView(mPane);
    return view ? view->currentIndex().siblingAtColumn(0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>() : Akonadi::Item();
}

std::shared_ptr<KMime::Message> ClassicMessageList::currentMessage() const
{
    if (!mPane) {
        return nullptr;
    }
    // As currentItem(): read, not selected.
    if (currentIsSelected()) {
        return mPane->currentMessage();
    }
    const Akonadi::Item item = currentItem();
    return item.hasPayload<std::shared_ptr<KMime::Message>>() ? item.payload<std::shared_ptr<KMime::Message>>() : nullptr;
}

Akonadi::Item::List ClassicMessageList::selectedItems(bool includeCollapsedChildren) const
{
    return mPane ? mPane->selectionAsMessageItemList(includeCollapsedChildren) : Akonadi::Item::List();
}

QList<Akonadi::Item::Id> ClassicMessageList::selectedItemIds(bool includeCollapsedChildren) const
{
    return mPane ? mPane->selectionAsMessageItemListId(includeCollapsedChildren) : QList<Akonadi::Item::Id>();
}

Akonadi::Item::List ClassicMessageList::currentThreadItems() const
{
    return mPane ? mPane->currentThreadAsMessageList() : Akonadi::Item::List();
}

std::optional<MessageListView::SelectionStats> ClassicMessageList::selectionStats(bool includeCollapsedChildren) const
{
    SelectionStats stats;
    if (!mPane || !mPane->getSelectionStats(stats.selected, stats.selectedVisible, &stats.allInOneThread, includeCollapsedChildren)) {
        return std::nullopt;
    }
    return stats;
}

QItemSelectionModel *ClassicMessageList::itemSelectionModel() const
{
    return mPane ? mPane->currentItemSelectionModel() : nullptr;
}

void ClassicMessageList::selectAll()
{
    if (mPane) {
        mPane->selectAll();
    }
}

void ClassicMessageList::invertSelection()
{
    if (QTreeView *view = messageListView(mPane)) {
        KMail::MessageListSelection::invertSelection(view);
    }
}

void ClassicMessageList::selectSimilar()
{
    if (QTreeView *view = messageListView(mPane)) {
        const QModelIndex current = view->currentIndex().siblingAtColumn(0);
        KMail::MessageListSelection::select(view, KMail::MessageListSelection::similarMessages(current, messageSubject), current);
    }
}

bool ClassicMessageList::selectItems(const QList<Akonadi::Item::Id> &ids, Akonadi::Item::Id current, bool requireAll)
{
    QTreeView *view = messageListView(mPane);
    QItemSelectionModel *selection = view ? view->selectionModel() : nullptr;
    if (!selection || !view->model()) {
        return false;
    }
    // Every message has a row of its own, also inside a closed thread; group headers answer no id.
    const QSet<Akonadi::Item::Id> wanted(ids.cbegin(), ids.cend());
    QSet<Akonadi::Item::Id> foundIds;
    QItemSelection rows;
    QModelIndex firstRow;
    QModelIndex currentRow;
    const QAbstractItemModel *model = view->model();
    QModelIndexList pending{QModelIndex()};
    while (!pending.isEmpty()) {
        const QModelIndex parent = pending.takeLast();
        for (int row = 0, count = model->rowCount(parent); row < count; ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            if (const QVariant id = index.data(KMail::MessageListSelection::itemIdRole); id.isValid()) {
                if (id.toLongLong() == current) {
                    currentRow = index;
                }
                if (wanted.contains(id.toLongLong())) {
                    foundIds.insert(id.toLongLong());
                    rows.select(index, index);
                    if (!firstRow.isValid()) {
                        firstRow = index;
                    }
                }
            }
            if (model->hasChildren(index)) {
                pending.append(index);
            }
        }
    }
    if (requireAll && (foundIds.size() != wanted.size() || (current >= 0 && !currentRow.isValid()))) {
        return false;
    }
    if (!currentRow.isValid()) {
        if (!firstRow.isValid()) {
            return false;
        }
        currentRow = firstRow;
    }
    // Exactly the requested messages, with the current row selected only if it was: an unselected current message
    // must not join a later Delete or Move. Every requested message's thread opens, so none is selected out of sight.
    const QModelIndexList selectedRows = rows.indexes();
    for (const QModelIndex &row : selectedRows) {
        for (QModelIndex parent = row.parent(); parent.isValid(); parent = parent.parent()) {
            view->expand(parent);
        }
    }
    // messagelib announces the current message only when the selection changes with it selected; any other current
    // message, unselected or within the same selection, is announced here, so the preview shows it.
    bool announced = false;
    const QMetaObject::Connection watch = connect(mPane, &MessageList::Pane::messageSelected, this, [&announced]() {
        announced = true;
    });
    selection->setCurrentIndex(currentRow, QItemSelectionModel::NoUpdate);
    selection->select(rows, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    disconnect(watch);
    view->scrollTo(currentRow, QAbstractItemView::PositionAtCenter);
    if (!announced) {
        if (const auto item = currentRow.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>(); item.isValid()) {
            Q_EMIT messageSelected(item);
        }
    }
    return true;
}

bool ClassicMessageList::isThreaded() const
{
    return mPane && mPane->isThreaded();
}

MessageListView::MessageSet ClassicMessageList::selectionAsMessageSet(bool includeCollapsedChildren) const
{
    return mPane ? mPane->selectionAsPersistentSet(includeCollapsedChildren) : noMessageSet;
}

MessageListView::MessageSet ClassicMessageList::currentThreadAsMessageSet() const
{
    return mPane ? mPane->currentThreadAsPersistentSet() : noMessageSet;
}

Akonadi::Item::List ClassicMessageList::itemsOf(MessageSet set) const
{
    if (!mPane || set == noMessageSet) {
        return {};
    }
    return mPane->itemListFromPersistentSet(set);
}

void ClassicMessageList::markAboutToBeRemoved(MessageSet set, bool mark)
{
    if (mPane && set != noMessageSet) {
        mPane->markMessageItemsAsAboutToBeRemoved(set, mark);
    }
}

void ClassicMessageList::deleteMessageSet(MessageSet set)
{
    if (mPane && set != noMessageSet) {
        mPane->deletePersistentSet(set);
    }
}

bool ClassicMessageList::selectNext(Messages messages, ExistingSelection existing, bool centerItem, bool loop)
{
    return mPane && mPane->selectNextMessageItem(toCore(messages), toCore(existing), centerItem, loop);
}

bool ClassicMessageList::selectPrevious(Messages messages, ExistingSelection existing, bool centerItem, bool loop)
{
    return mPane && mPane->selectPreviousMessageItem(toCore(messages), toCore(existing), centerItem, loop);
}

bool ClassicMessageList::focusNext(Messages messages, bool centerItem, bool loop)
{
    return mPane && mPane->focusNextMessageItem(toCore(messages), centerItem, loop);
}

bool ClassicMessageList::focusPrevious(Messages messages, bool centerItem, bool loop)
{
    return mPane && mPane->focusPreviousMessageItem(toCore(messages), centerItem, loop);
}

void ClassicMessageList::selectFocused(bool centerItem)
{
    if (mPane) {
        mPane->selectFocusedMessageItem(centerItem);
    }
}

bool ClassicMessageList::selectFirst(Messages messages, bool centerItem)
{
    return mPane && mPane->selectFirstMessageItem(toCore(messages), centerItem);
}

bool ClassicMessageList::selectLast(Messages messages, bool centerItem)
{
    return mPane && mPane->selectLastMessageItem(toCore(messages), centerItem);
}

void ClassicMessageList::focusView()
{
    if (mPane) {
        mPane->focusView();
    }
}

void ClassicMessageList::setCurrentThreadExpanded(bool expand)
{
    if (mPane) {
        mPane->setCurrentThreadExpanded(expand);
    }
}

void ClassicMessageList::setAllThreadsExpanded(bool expand)
{
    if (mPane) {
        mPane->setAllThreadsExpanded(expand);
    }
}

void ClassicMessageList::selectCurrentThread()
{
    if (QTreeView *view = messageListView(mPane)) {
        const QModelIndex root = KMail::MessageListSelection::threadRoot(view->currentIndex());
        KMail::MessageListSelection::select(view, KMail::MessageListSelection::threadMessages(root), view->currentIndex());
    }
}

void ClassicMessageList::selectAdjacentThread(bool forward)
{
    if (QTreeView *view = messageListView(mPane)) {
        const QModelIndex target = KMail::MessageListSelection::adjacentThread(view->currentIndex(), forward);
        if (target.isValid()) {
            KMail::MessageListSelection::select(view, {target}, target);
        }
    }
}

void ClassicMessageList::focusSearch(const QString &selectedText)
{
    if (mPane) {
        mPane->focusQuickSearch(selectedText);
    }
}

bool ClassicMessageList::searchHasFocus() const
{
    return mPane && mPane->searchEditHasFocus();
}

QList<MessageListView::SearchTerm> ClassicMessageList::searchTerms() const
{
    if (!mPane) {
        return {};
    }
    return searchTermsFromCommands(mPane->searchLineCommands());
}

void ClassicMessageList::setSearchPlaceholder(const QString &text)
{
    if (mPane) {
        mPane->setQuickSearchClickMessage(text);
    }
}

QWidget *ClassicMessageList::searchRow() const
{
    if (!mPane) {
        return nullptr;
    }
    // The current tab's row may be in a toolbar, where it is no longer the tab's child.
    QWidget *tab = mPane->currentWidget();
    QWidget *row = KMail::SearchFieldAction::searchRowOf(tab);
    if (!row && tab) {
        row = tab->findChild<MessageList::Core::QuickSearchLine *>();
    }
    return row;
}

QList<QWidget *> ClassicMessageList::searchRows() const
{
    QList<QWidget *> rows;
    if (!mPane) {
        return rows;
    }
    const QList<MessageList::Core::QuickSearchLine *> found = mPane->findChildren<MessageList::Core::QuickSearchLine *>();
    for (MessageList::Core::QuickSearchLine *other : found) {
        rows.append(other);
    }
    if (QWidget *row = searchRow(); row && !rows.contains(row)) {
        rows.append(row);
    }
    return rows;
}

void ClassicMessageList::reloadStatusFilters()
{
    if (mPane) {
        mPane->populateStatusFilterCombo();
    }
}

void ClassicMessageList::reloadTags()
{
    if (mPane) {
        mPane->updateTagComboBox();
    }
}

#include "moc_classicmessagelist.cpp"
