/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "opusmessagelist.h"
#include "messagelistselection.h"
#include "opusmessagemodel.h"
#include "opusmessagetree.h"
#include "searchfieldactions.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/MessageFolderAttribute>
#include <Akonadi/MessageStatus>
#include <KLocalizedString>
#include <KMime/Message>
#include <MessageList/MessageModel>
#include <MessageList/QuickSearchLine>

#include <QAbstractButton>
#include <QAbstractProxyModel>
#include <QButtonGroup>
#include <QHash>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QVBoxLayout>

#include <chrono>
#include <utility>

using namespace KMail;
using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

namespace
{
// Object names inside messagelib's MessageList::Core::QuickSearchLine, as StatusFilterActions finds them.
constexpr auto searchFieldName = "quicksearch"_L1;
constexpr auto statusButtonsName = "mSearchStatusButtons"_L1;
constexpr auto statusGroupName = "mButtonGroup"_L1;
/** Whether every thread above @p row is open in @p tree, so the row can be seen. */
bool isVisible(const QTreeView *tree, const QModelIndex &row)
{
    for (QModelIndex parent = row.parent(); parent.isValid(); parent = parent.parent()) {
        if (!tree->isExpanded(parent)) {
            return false;
        }
    }
    return true;
}
}

OpusMessageList::OpusMessageList(QAbstractItemModel *entityTreeModel, KSharedConfig::Ptr config, QWidget *parentWidget, QObject *parent)
    : MessageListView(parent)
    , mEntityTreeModel(entityTreeModel)
    , mConfig(config ? std::move(config) : KSharedConfig::openConfig())
    , mFolderSelection(new QItemSelectionModel(entityTreeModel, this))
    , mMessages(new MessageList::MessageModel(this))
    , mModel(new OpusMessageModel(this))
    , mBox(new QWidget(parentWidget))
    , mSearchRow(new MessageList::Core::QuickSearchLine(mBox))
    , mTree(new OpusMessageTree(mBox))
{
    mBox->setObjectName(u"opusMessageList"_s);
    auto layout = new QVBoxLayout(mBox);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    // Named as messagelib names the row on each Classic tab.
    mSearchRow->setObjectName(u"quicksearchline"_s);
    layout->addWidget(mSearchRow);
    layout->addWidget(mTree, 1);
    mBox->setFocusProxy(mTree);
    // messagelib enables the field once a folder is shown.
    if (QLineEdit *field = searchField()) {
        field->setEnabled(false);
    }

    mMessages->setEntityTreeModel(entityTreeModel);
    mMessages->setCollectionSelectionModel(mFolderSelection);
    mModel->setSourceModel(mMessages);
    mTree->setModel(mModel);
    applyFolderSettings();

    // messagelib reports its loading progress from the model behind MessageModel, whose type is not public.
    if (QAbstractItemModel *engine = mMessages->sourceModel()) {
        connect(engine, SIGNAL(statusMessage(QString)), this, SIGNAL(statusMessage(QString)));
    }

    connect(mTree->selectionModel(), &QItemSelectionModel::selectionChanged, this, &OpusMessageList::viewSelectionChanged);
    // The current message stays shown whatever the filter, selected or not; moving onto a row already selected
    // changes no selection, so the current row is followed on its own.
    connect(mTree->selectionModel(), &QItemSelectionModel::currentChanged, this, [this](const QModelIndex &current) {
        mModel->setKeptVisible(current.isValid() ? mModel->shownItem(current).id() : Akonadi::Item::Id(-1));
    });
    connect(mTree.data(), &QAbstractItemView::activated, this, [this](const QModelIndex &index) {
        const Akonadi::Item item = mModel->shownItem(index);
        if (item.isValid()) {
            Q_EMIT messageActivated(item);
        }
    });
    // The tree has already moved the current row when a thread opens or closes.
    connect(mTree.data(), &QTreeView::expanded, this, [this](const QModelIndex &index) {
        Q_EMIT messageExpanded(mModel->ownItem(index));
        announceCurrent();
    });
    connect(mTree.data(), &QTreeView::collapsed, this, [this](const QModelIndex &index) {
        Q_EMIT messageCollapsed(mModel->ownItem(index));
        announceCurrent();
    });

    // messagelib fills the list in steps from the event loop; the pre-selection waits for the rows.
    mPreSelectionTimer.setSingleShot(true);
    mPreSelectionTimer.setInterval(0);
    connect(&mPreSelectionTimer, &QTimer::timeout, this, &OpusMessageList::applyPreSelection);
    const auto preSelectSoon = [this]() {
        if (mPendingPreSelection) {
            mPreSelectionTimer.start();
        }
    };
    connect(mModel, &QAbstractItemModel::rowsInserted, this, preSelectSoon);
    connect(mModel, &QAbstractItemModel::layoutChanged, this, preSelectSoon);
    connect(mModel, &QAbstractItemModel::modelReset, this, &OpusMessageList::modelWasReset);

    // The search row filters the rows: typing once it pauses, as messagelib waits too, and the rest at once.
    mSearchTimer.setSingleShot(true);
    mSearchTimer.setInterval(300ms);
    connect(&mSearchTimer, &QTimer::timeout, this, &OpusMessageList::applySearch);
    connect(mSearchRow.data(), &MessageList::Core::QuickSearchLine::searchEditTextEdited, this, [this]() {
        mSearchTimer.start();
    });
    connect(mSearchRow.data(), &MessageList::Core::QuickSearchLine::searchOptionChanged, this, &OpusMessageList::applySearch);
    connect(mSearchRow.data(), &MessageList::Core::QuickSearchLine::statusButtonsClicked, this, &OpusMessageList::applySearch);
    connect(mSearchRow.data(), &MessageList::Core::QuickSearchLine::clearButtonClicked, this, &OpusMessageList::applySearch);
    connect(mSearchRow.data(), &MessageList::Core::QuickSearchLine::forceLostFocus, this, &MessageListView::focusLeft);
    const auto noSavedFilters = [this]() {
        Q_EMIT statusMessage(i18nc("@info:status",
                                   "The Opus MC message list cannot save or apply saved filters yet; the Classic message list, in View > Message List, "
                                   "can."));
    };
    connect(mSearchRow.data(), &MessageList::Core::QuickSearchLine::saveFilter, this, noSavedFilters);
    connect(mSearchRow.data(), &MessageList::Core::QuickSearchLine::activateFilter, this, [noSavedFilters](MessageList::Core::Filter *filter) {
        // messagelib hands the loaded filter to whoever applies it. Its type is not exported, but it is a QObject
        // first, so it can still be let go.
        if (filter) {
            reinterpret_cast<QObject *>(filter)->deleteLater();
        }
        noSavedFilters();
    });
}

OpusMessageList::~OpusMessageList()
{
    mPreSelectionTimer.stop();
    mSearchTimer.stop();
    if (mSearchRow) {
        disconnect(mSearchRow.data(), nullptr, this, nullptr);
    }
    if (mTree) {
        disconnect(mTree.data(), nullptr, this, nullptr);
        if (QItemSelectionModel *selection = mTree->selectionModel()) {
            disconnect(selection, nullptr, this, nullptr);
        }
        mTree->setModel(nullptr);
    }
    disconnect(mModel, nullptr, this, nullptr);
    // The rows go before messagelib's model, and that before the folder it shows.
    delete std::exchange(mModel, nullptr);
    delete std::exchange(mMessages, nullptr);
    delete std::exchange(mFolderSelection, nullptr);
}

OpusMessageModel *OpusMessageList::model() const
{
    return mModel;
}

OpusMessageTree *OpusMessageList::tree() const
{
    return mTree;
}

void OpusMessageList::setItemFilter(QAbstractProxyModel *filter, ItemFilterForFolder forFolder)
{
    if (!filter || !mEntityTreeModel) {
        return;
    }
    filter->setParent(this);
    filter->setSourceModel(mEntityTreeModel.data());
    mItemFilter = filter;
    mItemFilterForFolder = std::move(forFolder);
    // messagelib reads the folder's messages through the filter; its folder selection is on the filter too.
    mMessages->setCollectionSelectionModel(nullptr);
    mMessages->setEntityTreeModel(filter);
    auto selection = new QItemSelectionModel(filter, this);
    mMessages->setCollectionSelectionModel(selection);
    delete std::exchange(mFolderSelection, selection);
}

QLineEdit *OpusMessageList::searchField() const
{
    return mSearchRow ? mSearchRow->findChild<QLineEdit *>(searchFieldName) : nullptr;
}

void OpusMessageList::applySearch()
{
    mSearchTimer.stop();
    // The buttons rather than QuickSearchLine::status(), which messagelib leaves as it was when it clears them.
    QList<Akonadi::MessageStatus> statuses;
    const auto buttons = mSearchRow ? mSearchRow->findChild<QWidget *>(statusButtonsName) : nullptr;
    if (const auto group = buttons ? buttons->findChild<QButtonGroup *>(statusGroupName, Qt::FindDirectChildrenOnly) : nullptr) {
        const QList<QAbstractButton *> all = group->buttons();
        for (QAbstractButton *button : all) {
            if (button->isChecked()) {
                Akonadi::MessageStatus status;
                status.fromQInt32(static_cast<qint32>(group->id(button)));
                statuses.append(status);
            }
        }
    }
    // The current message stays while it is current, matching or not, as the roadmap's filters keep it; kept before
    // filtering, also when it is not selected.
    mModel->setKeptVisible(currentItem().id());
    mModel->setSearchFilter(MessageSearchFilter(searchTerms(), statuses));
}

void OpusMessageList::resetSearchForFolder()
{
    if (mSearchRow && !SearchFieldActions::isSearchLocked(mSearchRow)) {
        mSearchTimer.stop();
        if (QLineEdit *field = searchField()) {
            field->clear();
        }
        mSearchRow->resetFilter();
    }
    applySearch();
}

OpusMessageListFolderSettings OpusMessageList::folderSettings() const
{
    return mSettings;
}

void OpusMessageList::setFolderSettings(const OpusMessageListFolderSettings &settings)
{
    if (mSettings == settings) {
        return;
    }
    const bool threadingChanged = mSettings.threaded != settings.threaded;
    mSettings = settings;
    mSettings.write(mConfig, mFolder);
    if (threadingChanged && mFolder.isValid()) {
        // messagelib loads the folder again to thread it differently; keep the selected message.
        saveCurrentSelection();
        mPendingPreSelection = PreSelection::LastSelected;
    }
    applyFolderSettings();
}

QWidget *OpusMessageList::widget() const
{
    return mBox;
}

Akonadi::Collection OpusMessageList::currentFolder() const
{
    return mFolder;
}

void OpusMessageList::setCurrentFolder(const Akonadi::Collection &folder, const QModelIndex &folderIndex, PreSelection preSelection)
{
    if (mFolder.isValid()) {
        saveCurrentSelection();
    }
    mFolder = folder;
    mSettings = OpusMessageListFolderSettings::read(mConfig, folder);
    mLastSelectedInFolder = OpusMessageListFolderSettings::lastSelected(mConfig, folder);
    mPendingPreSelection.reset();
    if (preSelection != PreSelection::None) {
        mPendingPreSelection = preSelection;
    }
    mModel->setShowsRecipients(folder.hasAttribute<Akonadi::MessageFolderAttribute>()
                               && folder.attribute<Akonadi::MessageFolderAttribute>()->isOutboundFolder());
    if (mSearchRow) {
        mSearchRow->setContainsOutboundMessages(mModel->showsRecipients());
        if (QLineEdit *field = searchField()) {
            field->setEnabled(folder.isValid());
        }
    }
    resetSearchForFolder();
    // The previous folder's current message is no exception to the new folder's filter.
    mModel->setKeptVisible(-1);
    if (mTree) {
        // As the Classic list: messages of a folder that cannot lose them are copied, not moved.
        mTree->setDragActions(folder.rights().testFlag(Akonadi::Collection::CanDeleteItem) ? Qt::DropActions(Qt::CopyAction | Qt::MoveAction)
                                                                                           : Qt::DropActions(Qt::CopyAction));
    }

    QModelIndex entityIndex = folderIndex;
    if (mEntityTreeModel && folder.isValid() && entityIndex.model() != mEntityTreeModel.data()) {
        entityIndex = Akonadi::EntityTreeModel::modelIndexForCollection(mEntityTreeModel.data(), folder);
    }
    showFolder(folder.isValid() ? entityIndex : QModelIndex());
}

void OpusMessageList::showFolder(const QModelIndex &entityIndex)
{
    // A new folder selection, and so a new messagelib storage, as the Classic list makes for each folder: messagelib
    // loads the folder afresh, with its own threading cache.
    QAbstractItemModel *folders = mEntityTreeModel.data();
    QModelIndex index = entityIndex;
    if (mItemFilter) {
        if (mItemFilterForFolder) {
            mItemFilterForFolder(mItemFilter, mFolder);
        }
        folders = mItemFilter;
        index = entityIndex.isValid() ? mItemFilter->mapFromSource(entityIndex) : QModelIndex();
    }
    auto selection = new QItemSelectionModel(folders, this);
    if (index.isValid()) {
        selection->select(index, QItemSelectionModel::Select);
    }
    mFolderIndex = entityIndex;
    // Without a folder, changing the threading does not load anything.
    mMessages->setCollectionSelectionModel(nullptr);
    applyFolderSettings();
    mMessages->setCollectionSelectionModel(selection);
    delete std::exchange(mFolderSelection, selection);
}

void OpusMessageList::applyFolderSettings()
{
    mModel->setDateGroupsShown(mSettings.dateGroups);
    mModel->sort(0, mSettings.sortOrder);
    mMessages->setThreading(mSettings.threaded ? MessageList::Core::Aggregation::PerfectReferencesAndSubject : MessageList::Core::Aggregation::NoThreading);
}

void OpusMessageList::resetModelStorage()
{
    if (!mFolder.isValid()) {
        return;
    }
    saveCurrentSelection();
    mPendingPreSelection = PreSelection::LastSelected;
    QModelIndex entityIndex = mFolderIndex;
    if (!entityIndex.isValid() && mEntityTreeModel) {
        entityIndex = Akonadi::EntityTreeModel::modelIndexForCollection(mEntityTreeModel.data(), mFolder);
    }
    showFolder(entityIndex);
}

void OpusMessageList::reloadGlobalConfiguration()
{
    if (mFolder.isValid()) {
        const OpusMessageListFolderSettings saved = OpusMessageListFolderSettings::read(mConfig, mFolder);
        if (saved != mSettings) {
            setFolderSettings(saved);
        }
    }
    if (mTree) {
        // Fonts and spacing may have changed, and with them every row's height.
        mTree->doItemsLayout();
        mTree->viewport()->update();
    }
}

void OpusMessageList::saveCurrentSelection()
{
    if (!mFolder.isValid()) {
        return;
    }
    const Akonadi::Item item = currentItem();
    if (item.isValid()) {
        mLastSelectedInFolder = item.id();
        OpusMessageListFolderSettings::setLastSelected(mConfig, mFolder, item.id());
    }
}

Akonadi::Item OpusMessageList::currentItem() const
{
    return mTree ? mModel->shownItem(mTree->currentIndex()) : Akonadi::Item();
}

std::shared_ptr<KMime::Message> OpusMessageList::currentMessage() const
{
    const Akonadi::Item item = currentItem();
    if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
        return nullptr;
    }
    return item.payload<std::shared_ptr<KMime::Message>>();
}

Akonadi::Item::List OpusMessageList::selectedItems(bool includeCollapsedChildren) const
{
    Akonadi::Item::List items;
    QItemSelectionModel *selection = itemSelectionModel();
    if (!selection) {
        return items;
    }
    QSet<Akonadi::Item::Id> seen;
    const QModelIndexList rows = selection->selectedRows();
    for (const QModelIndex &row : rows) {
        const Akonadi::Item::List rowItems = mModel->rowItems(row, includeCollapsedChildren);
        for (const Akonadi::Item &item : rowItems) {
            if (!seen.contains(item.id())) {
                seen.insert(item.id());
                items.append(item);
            }
        }
    }
    return items;
}

QList<Akonadi::Item::Id> OpusMessageList::selectedItemIds(bool includeCollapsedChildren) const
{
    QList<Akonadi::Item::Id> ids;
    const Akonadi::Item::List items = selectedItems(includeCollapsedChildren);
    ids.reserve(items.size());
    for (const Akonadi::Item &item : items) {
        ids.append(item.id());
    }
    return ids;
}

Akonadi::Item::List OpusMessageList::currentThreadItems() const
{
    if (!mTree || !mTree->currentIndex().isValid()) {
        return {};
    }
    return mModel->threadItems(OpusMessageModel::topOf(mTree->currentIndex()));
}

std::optional<MessageListView::SelectionStats> OpusMessageList::selectionStats(bool includeCollapsedChildren) const
{
    SelectionStats stats;
    QItemSelectionModel *selection = itemSelectionModel();
    if (!selection || !mTree) {
        return stats;
    }
    stats.selected = selectedItems(includeCollapsedChildren);
    const QModelIndexList rows = selection->selectedRows();
    QSet<Akonadi::Item::Id> seen;
    QModelIndex thread;
    bool oneThread = !rows.isEmpty();
    for (const QModelIndex &row : rows) {
        if (isVisible(mTree, row)) {
            const Akonadi::Item shown = mModel->shownItem(row);
            if (shown.isValid() && !seen.contains(shown.id())) {
                seen.insert(shown.id());
                stats.selectedVisible.append(shown);
            }
        }
        const QModelIndex top = OpusMessageModel::topOf(row);
        if (!thread.isValid()) {
            thread = top;
        } else if (top != thread) {
            oneThread = false;
        }
    }
    stats.allInOneThread = oneThread;
    return stats;
}

QItemSelectionModel *OpusMessageList::itemSelectionModel() const
{
    return mTree ? mTree->selectionModel() : nullptr;
}

void OpusMessageList::selectAll()
{
    if (mTree) {
        mTree->selectAll();
    }
}

void OpusMessageList::invertSelection()
{
    if (mTree) {
        MessageListSelection::invertSelection(mTree);
    }
}

void OpusMessageList::selectSimilar()
{
    if (!mTree) {
        return;
    }
    const QModelIndex current = mTree->currentIndex().siblingAtColumn(0);
    if (!current.isValid()) {
        return;
    }
    const auto subjectOf = [](const QModelIndex &index) {
        return index.data(OpusMessageModel::SubjectRole).toString();
    };
    MessageListSelection::select(mTree, MessageListSelection::similarMessages(current, subjectOf), current);
}

bool OpusMessageList::selectItems(const QList<Akonadi::Item::Id> &ids, Akonadi::Item::Id current, bool requireAll)
{
    QItemSelectionModel *selection = itemSelectionModel();
    if (!selection || !mTree) {
        return false;
    }
    // Each message's own row: a closed thread's row stands for its latest message, which has a row of its own too.
    QHash<Akonadi::Item::Id, QPersistentModelIndex> rowsById;
    const QModelIndexList all = mModel->rowsInOrder();
    for (const QModelIndex &row : all) {
        rowsById.insert(mModel->ownItem(row).id(), row);
    }
    QList<Akonadi::Item::Id> found;
    for (const Akonadi::Item::Id id : ids) {
        if (rowsById.contains(id)) {
            found.append(id);
        } else if (requireAll) {
            return false;
        }
    }
    const bool currentFound = current >= 0 && rowsById.contains(current);
    if ((current >= 0 && !currentFound && requireAll) || (found.isEmpty() && !currentFound)) {
        return false;
    }
    // Open every thread whose closed row shows another message than a requested one first: opening a thread moves
    // the tree's current row, and changes which message its row stands for.
    QList<Akonadi::Item::Id> shown = found;
    if (currentFound) {
        shown.append(current);
    }
    for (const Akonadi::Item::Id id : std::as_const(shown)) {
        const QModelIndex top = OpusMessageModel::topOf(rowsById.value(id));
        if (mModel->shownItem(top).id() != id) {
            mTree->setThreadOpen(top, true);
        }
    }
    // Now each message has a row standing for it: its closed thread's, or its own.
    const auto rowFor = [this, &rowsById](Akonadi::Item::Id id) -> QModelIndex {
        const QModelIndex row = rowsById.value(id);
        const QModelIndex top = OpusMessageModel::topOf(row);
        return mModel->shownItem(top).id() == id ? top : row.siblingAtColumn(0);
    };
    QItemSelection rows;
    for (const Akonadi::Item::Id id : std::as_const(found)) {
        const QModelIndex row = rowFor(id);
        rows.select(row, row);
    }
    const QModelIndex currentRow = rowFor(currentFound ? current : found.constFirst());
    mPendingPreSelection.reset();
    // Exactly the requested messages, with the current row selected only if it was: an unselected current message
    // must not join a later Delete or Move.
    // The current message is announced by every call, whether or not the selection changed, selected or not, and
    // even when it was announced before, so a cleared or recreated preview shows it; an unselected one does not join
    // the selection.
    bool announced = false;
    const QMetaObject::Connection watch = connect(this, &OpusMessageList::messageSelected, this, [&announced]() {
        announced = true;
    });
    selection->setCurrentIndex(currentRow, QItemSelectionModel::NoUpdate);
    selection->select(rows, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    if (selection->isSelected(currentRow)) {
        announceCurrent();
    }
    disconnect(watch);
    mTree->scrollTo(currentRow, QAbstractItemView::PositionAtCenter);
    if (!announced) {
        if (const Akonadi::Item shown = mModel->shownItem(currentRow); shown.isValid()) {
            mAnnouncedItem = shown.id();
            Q_EMIT messageSelected(shown);
        }
    }
    return true;
}

bool OpusMessageList::isThreaded() const
{
    return mSettings.threaded;
}

MessageListView::MessageSet OpusMessageList::keep(const Akonadi::Item::List &items) const
{
    if (items.isEmpty()) {
        return noMessageSet;
    }
    const MessageSet set = mNextMessageSet++;
    mMessageSets.insert(set, items);
    return set;
}

MessageListView::MessageSet OpusMessageList::selectionAsMessageSet(bool includeCollapsedChildren) const
{
    return keep(selectedItems(includeCollapsedChildren));
}

MessageListView::MessageSet OpusMessageList::currentThreadAsMessageSet() const
{
    return keep(currentThreadItems());
}

Akonadi::Item::List OpusMessageList::itemsOf(MessageSet set) const
{
    return mMessageSets.value(set);
}

void OpusMessageList::markAboutToBeRemoved(MessageSet set, bool mark)
{
    const Akonadi::Item::List items = itemsOf(set);
    QList<Akonadi::Item::Id> ids;
    ids.reserve(items.size());
    for (const Akonadi::Item &item : items) {
        ids.append(item.id());
    }
    mModel->setAboutToBeRemoved(ids, mark);
}

void OpusMessageList::deleteMessageSet(MessageSet set)
{
    mMessageSets.remove(set);
}

QModelIndex OpusMessageList::step(const QModelIndex &from, Messages messages, bool forward, bool loop) const
{
    if (!mTree) {
        return {};
    }
    // Any message is a row the user can see; an unread one may be inside a closed thread.
    const QModelIndexList order = messages == Messages::Any ? MessageListSelection::visibleMessages(mTree) : mModel->rowsInOrder();
    const qsizetype count = order.size();
    if (count == 0) {
        return {};
    }
    const QModelIndex start = from.siblingAtColumn(0);
    const qsizetype position = start.isValid() ? order.indexOf(start) : -1;
    const Akonadi::Item::Id startShown = mModel->shownItem(start).id();
    for (qsizetype offset = 1; offset <= count; ++offset) {
        qsizetype i = 0;
        if (position < 0) {
            i = forward ? offset - 1 : count - offset;
        } else {
            i = position + (forward ? offset : -offset);
            if (i < 0 || i >= count) {
                if (!loop) {
                    return {};
                }
                i = (i % count + count) % count;
            }
        }
        const QModelIndex candidate = order.at(i);
        if (candidate == start || !(mModel->flags(candidate) & Qt::ItemIsSelectable)) {
            continue;
        }
        if (messages == Messages::UnreadOnly) {
            const Akonadi::Item own = mModel->ownItem(candidate);
            // The message the current row shows is where we are.
            if (own.id() == startShown || !OpusMessageModel::isUnread(own)) {
                continue;
            }
        }
        return candidate;
    }
    return {};
}

QModelIndex OpusMessageList::firstOrLast(Messages messages, bool first) const
{
    if (!mTree) {
        return {};
    }
    const QModelIndexList order = messages == Messages::Any ? MessageListSelection::visibleMessages(mTree) : mModel->rowsInOrder();
    for (qsizetype offset = 0, count = order.size(); offset < count; ++offset) {
        const QModelIndex candidate = order.at(first ? offset : count - 1 - offset);
        if (!(mModel->flags(candidate) & Qt::ItemIsSelectable)) {
            continue;
        }
        if (messages == Messages::UnreadOnly && !OpusMessageModel::isUnread(mModel->ownItem(candidate))) {
            continue;
        }
        return candidate;
    }
    return {};
}

QModelIndex OpusMessageList::reveal(const QModelIndex &row)
{
    const QModelIndex top = OpusMessageModel::topOf(row);
    if (mModel->shownItem(top).id() == mModel->ownItem(row).id()) {
        return top;
    }
    if (mTree) {
        mTree->setThreadOpen(top, true);
    }
    return row.siblingAtColumn(0);
}

void OpusMessageList::moveTo(const QModelIndex &target, std::optional<ExistingSelection> existing, bool centerItem)
{
    QItemSelectionModel *selection = itemSelectionModel();
    if (!selection || !target.isValid()) {
        return;
    }
    constexpr auto rows = QItemSelectionModel::Rows;
    const QModelIndex previous = selection->currentIndex();
    if (!existing) {
        selection->setCurrentIndex(target, QItemSelectionModel::NoUpdate);
    } else {
        switch (*existing) {
        case ExistingSelection::Clear:
            selection->setCurrentIndex(target, QItemSelectionModel::ClearAndSelect | rows);
            break;
        case ExistingSelection::Expand:
            selection->setCurrentIndex(target, QItemSelectionModel::NoUpdate);
            selection->select(target, QItemSelectionModel::Select | rows);
            break;
        case ExistingSelection::GrowOrShrink:
            // Moving back onto the selection gives up the row left; moving away from it takes the new row.
            selection->setCurrentIndex(target, QItemSelectionModel::NoUpdate);
            if (selection->isSelected(target) && previous.isValid()) {
                selection->select(previous, QItemSelectionModel::Deselect | rows);
            } else {
                selection->select(target, QItemSelectionModel::Select | rows);
            }
            break;
        }
    }
    if (mTree) {
        mTree->scrollTo(target, centerItem ? QAbstractItemView::PositionAtCenter : QAbstractItemView::EnsureVisible);
    }
}

bool OpusMessageList::navigate(Messages messages, bool forward, std::optional<ExistingSelection> existing, bool centerItem, bool loop)
{
    if (!mTree) {
        return false;
    }
    QModelIndex target = step(mTree->currentIndex(), messages, forward, loop);
    if (!target.isValid()) {
        return false;
    }
    if (messages == Messages::UnreadOnly) {
        target = reveal(target);
    }
    moveTo(target, existing, centerItem);
    return true;
}

bool OpusMessageList::selectNext(Messages messages, ExistingSelection existing, bool centerItem, bool loop)
{
    return navigate(messages, true, existing, centerItem, loop);
}

bool OpusMessageList::selectPrevious(Messages messages, ExistingSelection existing, bool centerItem, bool loop)
{
    return navigate(messages, false, existing, centerItem, loop);
}

bool OpusMessageList::focusNext(Messages messages, bool centerItem, bool loop)
{
    return navigate(messages, true, std::nullopt, centerItem, loop);
}

bool OpusMessageList::focusPrevious(Messages messages, bool centerItem, bool loop)
{
    return navigate(messages, false, std::nullopt, centerItem, loop);
}

void OpusMessageList::selectFocused(bool centerItem)
{
    QItemSelectionModel *selection = itemSelectionModel();
    if (!selection || !mTree) {
        return;
    }
    const QModelIndex current = selection->currentIndex();
    if (!current.isValid() || selection->isSelected(current)) {
        return;
    }
    // Adds to the selection; QItemSelectionModel::Current would replace the selection made last.
    selection->select(current, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    if (centerItem) {
        mTree->scrollTo(current, QAbstractItemView::PositionAtCenter);
    }
}

bool OpusMessageList::selectFirst(Messages messages, bool centerItem)
{
    QModelIndex target = firstOrLast(messages, true);
    if (!target.isValid()) {
        return false;
    }
    if (messages == Messages::UnreadOnly) {
        target = reveal(target);
    }
    moveTo(target, ExistingSelection::Clear, centerItem);
    return true;
}

bool OpusMessageList::selectLast(Messages messages, bool centerItem)
{
    QModelIndex target = firstOrLast(messages, false);
    if (!target.isValid()) {
        return false;
    }
    if (messages == Messages::UnreadOnly) {
        target = reveal(target);
    }
    moveTo(target, ExistingSelection::Clear, centerItem);
    return true;
}

void OpusMessageList::focusView()
{
    if (mTree) {
        mTree->setFocus(Qt::OtherFocusReason);
    }
}

void OpusMessageList::setCurrentThreadExpanded(bool expand)
{
    if (mTree && mTree->currentIndex().isValid()) {
        mTree->setThreadOpen(mTree->currentIndex(), expand);
    }
}

void OpusMessageList::setAllThreadsExpanded(bool expand)
{
    if (!mTree) {
        return;
    }
    for (int row = 0, count = mModel->rowCount(); row < count; ++row) {
        mTree->setThreadOpen(mModel->index(row, 0), expand);
    }
}

void OpusMessageList::selectCurrentThread()
{
    if (!mTree) {
        return;
    }
    const QModelIndex current = mTree->currentIndex();
    const QModelIndex root = MessageListSelection::threadRoot(current);
    if (root.isValid()) {
        MessageListSelection::select(mTree, MessageListSelection::threadMessages(root), current);
    }
}

void OpusMessageList::selectAdjacentThread(bool forward)
{
    if (!mTree) {
        return;
    }
    const QModelIndex target = MessageListSelection::adjacentThread(mTree->currentIndex(), forward);
    if (target.isValid()) {
        MessageListSelection::select(mTree, {target}, target);
    }
}

void OpusMessageList::focusSearch(const QString &selectedText)
{
    if (mSearchRow) {
        mSearchRow->focusQuickSearch(selectedText);
    }
}

bool OpusMessageList::searchHasFocus() const
{
    const QLineEdit *field = searchField();
    return field && field->hasFocus();
}

QList<MessageListView::SearchTerm> OpusMessageList::searchTerms() const
{
    const QLineEdit *field = searchField();
    if (!field) {
        return {};
    }
    return searchTermsFromText(field->text(), mSearchRow->searchOptions());
}

void OpusMessageList::setSearchPlaceholder(const QString &text)
{
    if (QLineEdit *field = searchField()) {
        field->setPlaceholderText(text);
    }
}

QWidget *OpusMessageList::searchRow() const
{
    return mSearchRow;
}

QList<QWidget *> OpusMessageList::searchRows() const
{
    if (!mSearchRow) {
        return {};
    }
    return {mSearchRow.data()};
}

void OpusMessageList::reloadStatusFilters()
{
    // The status buttons are fixed; messagelib fills only its tag filter here, which this list does not have yet.
}

void OpusMessageList::reloadTags()
{
    // No tag filter yet.
}

void OpusMessageList::applyPreSelection()
{
    if (!mPendingPreSelection || !mTree || mModel->rowCount() == 0) {
        return;
    }
    const PreSelection mode = *mPendingPreSelection;
    mPendingPreSelection.reset();
    mPreSelecting = true;
    QModelIndex target;
    switch (mode) {
    case PreSelection::None:
    case PreSelection::LastSelected:
        break;
    case PreSelection::FirstUnreadCentered:
        target = firstOrLast(Messages::UnreadOnly, true);
        break;
    case PreSelection::NewestCentered:
    case PreSelection::OldestCentered: {
        const bool newest = mode == PreSelection::NewestCentered;
        qint64 best = 0;
        const QModelIndexList rows = mModel->rowsInOrder();
        for (const QModelIndex &row : rows) {
            const QDateTime date = OpusMessageModel::messageDate(mModel->ownItem(row));
            const qint64 seconds = date.isValid() ? date.toSecsSinceEpoch() : 0;
            if (!target.isValid() || (newest ? seconds > best : seconds < best)) {
                target = row;
                best = seconds;
            }
        }
        break;
    }
    }
    // As the Classic list: without its own choice, the message last selected in the folder.
    if (!target.isValid() && mode != PreSelection::None) {
        target = mModel->indexOf(mLastSelectedInFolder);
    }
    if (target.isValid()) {
        moveTo(reveal(target), ExistingSelection::Clear, mode != PreSelection::LastSelected);
    }
    mPreSelecting = false;
}

void OpusMessageList::viewSelectionChanged()
{
    if (!mPreSelecting) {
        // The user, or a command, chose before the folder finished loading.
        mPendingPreSelection.reset();
    }
    announceCurrent();
    Q_EMIT selectionChanged();
}

void OpusMessageList::announceCurrent()
{
    QItemSelectionModel *selection = itemSelectionModel();
    const QModelIndex current = selection ? selection->currentIndex() : QModelIndex();
    if (!current.isValid()) {
        mModel->setKeptVisible(-1);
        if (mAnnouncedItem >= 0) {
            mAnnouncedItem = -1;
            Q_EMIT messageSelected(Akonadi::Item());
        }
        return;
    }
    if (!selection->isSelected(current)) {
        // As after Ctrl+click on the current row: the preview keeps its message.
        return;
    }
    const Akonadi::Item shown = mModel->shownItem(current);
    if (shown.isValid() && shown.id() != mAnnouncedItem) {
        mAnnouncedItem = shown.id();
        // Shown, it stays while current, even once it no longer matches the search, as when it is read under Unread.
        mModel->setKeptVisible(shown.id());
        Q_EMIT messageSelected(shown);
    }
}

void OpusMessageList::modelWasReset()
{
    // The rows are new, with nothing current yet.
    mModel->setKeptVisible(-1);
    // The view's selection is cleared without a signal; tell the main window, as messagelib's list does.
    if (mAnnouncedItem >= 0) {
        mAnnouncedItem = -1;
        Q_EMIT messageSelected(Akonadi::Item());
    }
    Q_EMIT selectionChanged();
    if (mPendingPreSelection) {
        mPreSelectionTimer.start();
    }
}

#include "moc_opusmessagelist.cpp"
