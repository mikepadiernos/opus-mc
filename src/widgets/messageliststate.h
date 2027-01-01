/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagelistview.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>

#include <chrono>

class QLineEdit;

namespace KMail
{
/**
 * What switching between the Opus MC and Classic message lists carries over
 * (#401): the folder, the selected messages and the current one, the search
 * and status filters, and whether the list or its search field had the focus.
 * Unsaved edits are in composer windows, which a switch does not touch.
 */
struct MessageListState {
    enum class Focus {
        Elsewhere,
        List,
        Search,
    };

    Akonadi::Collection folder;
    /** The selected messages, as the rows show them: a closed thread by the message its row shows. */
    QList<Akonadi::Item::Id> selected;
    Akonadi::Item::Id current = -1;
    QString search;
    /** The checked status filters, by their actions' names; the main window fills them in from its actions. */
    QStringList statusFilters;
    bool searchLocked = false;
    Focus focus = Focus::Elsewhere;

    /** Reads @p list's state; @p focusWidget is the widget with the keyboard focus, if any. */
    [[nodiscard]] static MessageListState capture(const MessageListView &list, const QWidget *focusWidget);

    /** Puts the search text into @p list's search field, which filters the list as typing does. */
    void restoreSearch(const MessageListView &list) const;
    /** Gives the focus back to @p list or its search field, if either had it. */
    void restoreFocus(MessageListView &list) const;

    [[nodiscard]] bool operator==(const MessageListState &other) const = default;
};

/** The search field inside a list's search row, or nullptr. */
[[nodiscard]] QLineEdit *searchFieldOf(const QWidget *searchRow);

/**
 * Selects messages in a message list once it shows them (#401), as after a
 * switch, while the new list still loads the folder. It tries whenever rows
 * arrive and stops when the messages are selected, when anything else
 * selects first (the user, or a command), when the list shows another
 * folder, or after the timeout. It deletes itself when done.
 */
class MessageListSelectionRestorer : public QObject
{
    Q_OBJECT
public:
    MessageListSelectionRestorer(MessageListView *list,
                                 const QList<Akonadi::Item::Id> &ids,
                                 Akonadi::Item::Id current,
                                 std::chrono::milliseconds timeout,
                                 QObject *parent = nullptr);
    ~MessageListSelectionRestorer() override;

Q_SIGNALS:
    /** The wait is over; @p restored says whether the messages were selected. */
    void finished(bool restored);

private:
    void attempt();
    void finish(bool restored);

    QPointer<MessageListView> mList;
    QList<Akonadi::Item::Id> mIds;
    Akonadi::Item::Id mCurrent = -1;
    QTimer mRetry;
    QTimer mTimeout;
    QList<QMetaObject::Connection> mConnections;
    bool mSelecting = false;
    bool mFinished = false;
};
}
