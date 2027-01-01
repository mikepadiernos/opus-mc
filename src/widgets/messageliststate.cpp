/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messageliststate.h"

#include <MessageList/QuickSearchLine>

#include <QAbstractItemModel>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QWidget>

#include <utility>

using namespace KMail;
using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

namespace
{
/** Whether @p focusWidget is @p widget or inside it. */
bool holds(const QWidget *widget, const QWidget *focusWidget)
{
    return widget && focusWidget && (widget == focusWidget || widget->isAncestorOf(focusWidget));
}
}

QLineEdit *KMail::searchFieldOf(const QWidget *searchRow)
{
    // messagelib's name for the field in its search row.
    return searchRow ? searchRow->findChild<QLineEdit *>(u"quicksearch"_s) : nullptr;
}

MessageListState MessageListState::capture(const MessageListView &list, const QWidget *focusWidget)
{
    MessageListState state;
    state.folder = list.currentFolder();
    state.selected = list.selectedItemIds(false);
    state.current = list.currentItem().id();
    QWidget *row = list.searchRow();
    if (const QLineEdit *field = searchFieldOf(row)) {
        state.search = field->text();
    }
    if (const auto quickSearch = qobject_cast<const MessageList::Core::QuickSearchLine *>(row)) {
        state.searchOptions = static_cast<int>(quickSearch->searchOptions().toInt());
    }
    // The row first: the Classic list's rows are inside its widget, and either list's row may sit in a toolbar.
    if (holds(row, focusWidget)) {
        state.focus = Focus::Search;
    } else if (holds(list.widget(), focusWidget)) {
        state.focus = Focus::List;
    }
    return state;
}

MessageListState MessageListState::stillPending(const MessageListState &pending, const MessageListState &live, const Changes &changes)
{
    MessageListState state = pending;
    state.folder = live.folder;
    state.focus = live.focus;
    if (!live.selected.isEmpty()) {
        state.selected = live.selected;
        state.current = live.current;
    }
    if (changes.search) {
        state.search = live.search;
        state.searchOptions = live.searchOptions;
    }
    if (changes.statusFilters) {
        state.statusFilters = live.statusFilters;
    }
    if (changes.lock) {
        state.searchLocked = live.searchLocked;
    }
    return state;
}

void MessageListState::restoreSearch(const MessageListView &list) const
{
    QWidget *row = list.searchRow();
    // The choice first, so the text is read with it; it only matters, and messagelib only shows it, with a search.
    if (const auto quickSearch = qobject_cast<MessageList::Core::QuickSearchLine *>(row); quickSearch && !search.isEmpty() && searchOptions != 0) {
        quickSearch->setSearchOptions(MessageList::Core::SearchMessageByButtons::SearchOptions::fromInt(searchOptions));
    }
    if (QLineEdit *field = searchFieldOf(row); field && field->text() != search) {
        field->setText(search);
    }
}

void MessageListState::restoreFocus(MessageListView &list) const
{
    switch (focus) {
    case Focus::Elsewhere:
        break;
    case Focus::List:
        list.focusView();
        break;
    case Focus::Search:
        list.focusSearch();
        break;
    }
}

MessageListSelectionRestorer::MessageListSelectionRestorer(MessageListView *list,
                                                           const QList<Akonadi::Item::Id> &ids,
                                                           Akonadi::Item::Id current,
                                                           std::chrono::milliseconds timeout,
                                                           QObject *parent)
    : QObject(parent)
    , mList(list)
    , mFolder(list ? list->currentFolder() : Akonadi::Collection())
    , mIds(ids)
    , mCurrent(current)
{
    // Rows arrive in steps while a folder loads; try once they pause.
    mRetry.setSingleShot(true);
    mRetry.setInterval(50ms);
    connect(&mRetry, &QTimer::timeout, this, [this]() {
        attempt(Attempt::AllOrNothing);
    });
    // Once they stop, some requested messages may never come, such as one deleted meanwhile.
    mSettle.setSingleShot(true);
    mSettle.setInterval(settleTime);
    connect(&mSettle, &QTimer::timeout, this, [this]() {
        attempt(Attempt::WhatIsThere);
    });
    mTimeout.setSingleShot(true);
    connect(&mTimeout, &QTimer::timeout, this, [this]() {
        attempt(Attempt::Last);
    });
    mTimeout.start(timeout);

    QItemSelectionModel *selection = list ? list->itemSelectionModel() : nullptr;
    if (!selection || !selection->model() || (ids.isEmpty() && current < 0)) {
        // Nothing to wait for; finished() still comes after the caller has connected to it.
        QTimer::singleShot(0, this, [this]() {
            finish(false);
        });
        return;
    }
    const QAbstractItemModel *model = selection->model();
    const auto rowsArrived = [this]() {
        mRetry.start();
        mSettle.start();
    };
    mConnections = {
        connect(model, &QAbstractItemModel::rowsInserted, this, rowsArrived),
        connect(model, &QAbstractItemModel::layoutChanged, this, rowsArrived),
        connect(model, &QAbstractItemModel::modelReset, this, rowsArrived),
        // Another choice wins: a selection made by the user or a command. Focus alone, which makes a row current
        // without selecting it, does not count.
        connect(selection,
                &QItemSelectionModel::selectionChanged,
                this,
                [this, selection]() {
                    if (!mSelecting && selection->hasSelection()) {
                        finish(false);
                    }
                }),
        connect(list,
                &MessageListView::currentFolderChanged,
                this,
                [this]() {
                    finish(false);
                }),
        connect(list,
                &QObject::destroyed,
                this,
                [this]() {
                    finish(false);
                }),
    };
    rowsArrived();
}

MessageListSelectionRestorer::~MessageListSelectionRestorer() = default;

void MessageListSelectionRestorer::attempt(Attempt kind)
{
    if (mFinished) {
        return;
    }
    // The messages belong to the folder shown when it started; not every list says when it shows another.
    if (!mList || mList->currentFolder() != mFolder) {
        finish(false);
        return;
    }
    mSelecting = true;
    bool selected = mList->selectItems(mIds, mCurrent, true);
    if (!selected && kind != Attempt::AllOrNothing) {
        selected = mList->selectItems(mIds, mCurrent, false);
    }
    mSelecting = false;
    // With nothing there yet, as while a slow folder has not started loading, it waits on until the time is up.
    if (selected || kind == Attempt::Last) {
        finish(selected);
    }
}

void MessageListSelectionRestorer::finish(bool restored)
{
    if (mFinished) {
        return;
    }
    mFinished = true;
    mRetry.stop();
    mSettle.stop();
    mTimeout.stop();
    for (const QMetaObject::Connection &connection : std::as_const(mConnections)) {
        disconnect(connection);
    }
    mConnections.clear();
    Q_EMIT finished(restored);
    deleteLater();
}

#include "moc_messageliststate.cpp"
