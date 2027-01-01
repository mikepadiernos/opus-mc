/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "messageliststate.h"

#include <QAbstractItemModel>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QWidget>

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
    const QWidget *row = list.searchRow();
    if (const QLineEdit *field = searchFieldOf(row)) {
        state.search = field->text();
    }
    // The row first: the Classic list's rows are inside its widget, and either list's row may sit in a toolbar.
    if (holds(row, focusWidget)) {
        state.focus = Focus::Search;
    } else if (holds(list.widget(), focusWidget)) {
        state.focus = Focus::List;
    }
    return state;
}

void MessageListState::restoreSearch(const MessageListView &list) const
{
    if (QLineEdit *field = searchFieldOf(list.searchRow()); field && field->text() != search) {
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
    , mIds(ids)
    , mCurrent(current)
{
    // Rows arrive in steps while a folder loads; try once they pause.
    mRetry.setSingleShot(true);
    mRetry.setInterval(50ms);
    connect(&mRetry, &QTimer::timeout, this, &MessageListSelectionRestorer::attempt);
    mTimeout.setSingleShot(true);
    connect(&mTimeout, &QTimer::timeout, this, [this]() {
        finish(false);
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
    const auto retry = [this]() {
        mRetry.start();
    };
    mConnections = {
        connect(model, &QAbstractItemModel::rowsInserted, this, retry),
        connect(model, &QAbstractItemModel::layoutChanged, this, retry),
        connect(model, &QAbstractItemModel::modelReset, this, retry),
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
    mRetry.start();
}

MessageListSelectionRestorer::~MessageListSelectionRestorer() = default;

void MessageListSelectionRestorer::attempt()
{
    if (mFinished) {
        return;
    }
    if (!mList) {
        finish(false);
        return;
    }
    mSelecting = true;
    const bool selected = mList->selectItems(mIds, mCurrent);
    mSelecting = false;
    if (selected) {
        finish(true);
    }
}

void MessageListSelectionRestorer::finish(bool restored)
{
    if (mFinished) {
        return;
    }
    mFinished = true;
    mRetry.stop();
    mTimeout.stop();
    for (const QMetaObject::Connection &connection : std::as_const(mConnections)) {
        disconnect(connection);
    }
    mConnections.clear();
    Q_EMIT finished(restored);
    deleteLater();
}

#include "moc_messageliststate.cpp"
