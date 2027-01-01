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
 * with its "Search in" choice and status filters, and whether the list or its
 * search field had the focus. Unsaved edits are in composer windows, which a
 * switch does not touch.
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
    /** The current message, which need not be selected. */
    Akonadi::Item::Id current = -1;
    QString search;
    /** Where a lone search word is looked for: messagelib's SearchMessageByButtons::SearchOptions, as an int. */
    int searchOptions = 0;
    /** The checked status filters, by their actions' names; the main window fills them in from its actions. */
    QStringList statusFilters;
    bool searchLocked = false;
    Focus focus = Focus::Elsewhere;

    /** Reads @p list's state; @p focusWidget is the widget with the keyboard focus, if any. */
    [[nodiscard]] static MessageListState capture(const MessageListView &list, const QWidget *focusWidget);

    /** What the user changed while a carried state waited to be put back; each part overrides only its own. */
    struct Changes {
        /** The search text or its "Search in" choice, clearing included. */
        bool search = false;
        bool statusFilters = false;
        bool lock = false;

        [[nodiscard]] bool operator==(const Changes &other) const = default;
    };

    /**
     * What to carry over while @p pending, from an earlier switch, is still
     * being put back into the list @p live was read from, as when switching
     * again before its messages load: @p pending's selection, unless one was
     * made meanwhile, and its search, status filters, and Lock Search, each
     * unless @p changes says it was changed meanwhile; the focus is where it
     * is now.
     */
    [[nodiscard]] static MessageListState stillPending(const MessageListState &pending, const MessageListState &live, const Changes &changes);

    /** Puts the "Search in" choice, then the search text, into @p list's search row, which filters the list as typing does. */
    void restoreSearch(const MessageListView &list) const;
    /** Gives the focus back to @p list or its search field, if either had it. */
    void restoreFocus(MessageListView &list) const;

    [[nodiscard]] bool operator==(const MessageListState &other) const = default;
};

/** The search field inside a list's search row, or nullptr. */
[[nodiscard]] QLineEdit *searchFieldOf(const QWidget *searchRow);

/**
 * Selects messages in a message list once it shows them (#401), as after a
 * switch, while the new list still loads the folder it shows now.
 *
 * It tries whenever rows arrive and stops once every requested message is
 * selected. When rows stop arriving for settleTime() and some are there, or
 * at the timeout, it selects those it finds. It gives up when anything else
 * selects first (the user, or a command), or when the list shows another
 * folder. It deletes itself when done.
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

    /** How long rows must stop arriving before the messages found so far are selected. */
    static constexpr std::chrono::milliseconds settleTime{1500};

Q_SIGNALS:
    /** The wait is over; @p restored says whether any of the messages were selected. */
    void finished(bool restored);

private:
    enum class Attempt {
        /** While rows arrive: every message, or none. */
        AllOrNothing,
        /** Rows stopped arriving: those there, if any. */
        WhatIsThere,
        /** The time is up: those there, and done. */
        Last,
    };
    void attempt(Attempt kind);
    void finish(bool restored);

    QPointer<MessageListView> mList;
    Akonadi::Collection mFolder;
    QList<Akonadi::Item::Id> mIds;
    Akonadi::Item::Id mCurrent = -1;
    QTimer mRetry;
    QTimer mSettle;
    QTimer mTimeout;
    QList<QMetaObject::Connection> mConnections;
    bool mSelecting = false;
    bool mFinished = false;
};
}
