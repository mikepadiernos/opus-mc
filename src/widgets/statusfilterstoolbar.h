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
 * The Status filters toolbar above or below the message list (#237), built
 * from a MessageListToolBarLayout. It is off by default. Its context menu
 * moves it, sets its icon size and labels, restores its default, and hides it;
 * none of these changes the active filters or triggers a button.
 */
class StatusFiltersToolBar : public QToolBar
{
    Q_OBJECT
public:
    /** Returns the action with an object name, or nullptr. */
    using ActionLookup = std::function<QAction *(const QString &name)>;

    StatusFiltersToolBar(const MessageListToolBarLayout &layout, ActionLookup lookup, QWidget *parent = nullptr);
    ~StatusFiltersToolBar() override;

    [[nodiscard]] const MessageListToolBarLayout &toolBarLayout() const;
    /** Applies @p layout: its items, icon size, labels, and visibility. */
    void applyLayout(const MessageListToolBarLayout &layout);

    /** Builds the context menu's entries into @p menu; the toolbar's own context menu uses it. */
    void fillMenu(QMenu *menu);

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
};
} // namespace KMail
