/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QList>
#include <QObject>
#include <QPointer>

class KActionCollection;
class QAction;
class QButtonGroup;

namespace KMail
{
/**
 * The message list's status filters as checkable actions (#237): Unread,
 * Replied, Forwarded, Important, Action Item, Watched, Ignored, Has
 * Attachment, Has Invitation, Spam, and Ham.
 *
 * messagelib keeps these as plain buttons in its quick-search row. Each action
 * clicks the matching button of the current tab's row, so the list filters
 * exactly as before, and follows the buttons when the row changes them, such
 * as when a filter is cleared. The row's own buttons can then be hidden and
 * the actions shown in menus, shortcuts, the command bar, and the Status
 * filters toolbar.
 */
class StatusFilterActions : public QObject
{
    Q_OBJECT
public:
    struct Status {
        /** The action's object name, such as "messagelist_status_unread". */
        const char *name;
        /** messagelib's id for the status: Akonadi::MessageStatus::toQInt32(). */
        int value;
        const char *iconName;
    };

    /** The statuses in messagelib's order. */
    [[nodiscard]] static QList<Status> statuses();

    /** Creates the actions, in @p collection when given. */
    explicit StatusFilterActions(KActionCollection *collection, QObject *parent = nullptr);
    ~StatusFilterActions() override;

    [[nodiscard]] QList<QAction *> actions() const;

    /**
     * Follows the status buttons inside @p searchRow, a messagelib quick-search
     * row, or none. Without buttons the actions are disabled.
     */
    void setSearchRow(QWidget *searchRow);

    /**
     * Shows or hides the status buttons inside @p searchRow, and keeps them
     * hidden when messagelib shows the row again.
     */
    static void setInlineButtonsVisible(QWidget *searchRow, bool visible);

private:
    void updateFromButtons();

    QList<QAction *> mActions;
    QPointer<QButtonGroup> mGroup;
    QList<QMetaObject::Connection> mConnections;
};
} // namespace KMail
