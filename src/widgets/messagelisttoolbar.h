/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagelisttoolbarlayout.h"

#include <QToolBar>

#include <functional>

namespace KMail
{
/**
 * A toolbar above or below the message list (#237), built from a
 * MessageListToolBarLayout: the Search toolbar, shown by default, or the
 * Status filters toolbar, off by default. Its context menu moves it, sets its
 * icon size and labels, edits its buttons, restores its default, and hides
 * it; none of these changes the active search or filters or triggers a
 * button.
 */
class MessageListToolBar : public QToolBar
{
    Q_OBJECT
public:
    /** Returns the action with an object name, or nullptr. */
    using ActionLookup = std::function<QAction *(const QString &name)>;
    /** Returns the actions that can be added to the toolbar, in the order to offer them. */
    using ActionList = std::function<QList<QAction *>()>;

    MessageListToolBar(const MessageListToolBarLayout &layout, ActionLookup lookup, QWidget *parent = nullptr);
    ~MessageListToolBar() override;

    [[nodiscard]] const MessageListToolBarLayout &toolBarLayout() const;
    /** Applies @p layout: its items, icon size, labels, and visibility. */
    void applyLayout(const MessageListToolBarLayout &layout);
    /** Applies @p layout and reports it with layoutChanged(), as the context menu does, so it is saved. */
    void changeLayout(const MessageListToolBarLayout &layout);

    /** Builds the context menu's entries into @p menu; the toolbar's own context menu uses it. */
    void fillMenu(QMenu *menu);

    /** Sets what the editor offers to add; without it, only the actions already on the toolbar are known. */
    void setAvailableActions(ActionList available);

    /**
     * Opens the editor for the toolbar's buttons, also while the toolbar is
     * hidden. Accepting it applies the new buttons; canceling changes nothing.
     */
    void configure();

Q_SIGNALS:
    /** The layout changed from the toolbar; save it and place the toolbar again. */
    void layoutChanged(const KMail::MessageListToolBarLayout &layout);

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void rebuild();
    void change(const std::function<void(MessageListToolBarLayout &)> &edit);

    MessageListToolBarLayout mLayout;
    const ActionLookup mLookup;
    ActionList mAvailable;
};
} // namespace KMail
