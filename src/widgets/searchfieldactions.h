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
class QLineEdit;
class QMenu;

namespace KMail
{
/**
 * Lock search and the saved filters of the message list's search field as
 * actions (#237), named "messagelist_lock_search" and
 * "messagelist_saved_filters".
 *
 * messagelib keeps both as unnamed buttons inside its search field. Lock
 * search triggers the field's own lock button, so the field behaves as
 * before, and follows it, such as when Alt+Shift+Q locks it. Saved filters is
 * a menu with the field's saved filters, Save Filter, and Configure, which act
 * on the field as its own menu does. The field's buttons can then be hidden
 * and the actions shown in menus, shortcuts, the command bar, and toolbars.
 */
class SearchFieldActions : public QObject
{
    Q_OBJECT
public:
    /** Creates the actions, in @p collection when given. */
    explicit SearchFieldActions(KActionCollection *collection, QObject *parent = nullptr);
    ~SearchFieldActions() override;

    [[nodiscard]] QAction *lockSearch() const;
    [[nodiscard]] QAction *savedFilters() const;
    [[nodiscard]] QList<QAction *> actions() const;

    /**
     * Follows the search field inside @p searchRow, a messagelib quick-search
     * row, or none. Without the field's buttons the actions are disabled.
     */
    void setSearchRow(QWidget *searchRow);

    /** Shows or hides the lock and saved-filters buttons inside @p searchRow's search field. */
    static void setInlineButtonsVisible(QWidget *searchRow, bool visible);

    /** Whether the search field inside @p searchRow is locked, so it is kept when another folder is shown. */
    [[nodiscard]] static bool isSearchLocked(QWidget *searchRow);

Q_SIGNALS:
    /**
     * The field was locked or unlocked: through Lock Search, the field's own
     * button, or Alt+Shift+Q in the field; not emitted for following another
     * row.
     */
    void lockSearchChanged(bool locked);

private:
    void updateFromField();
    void fillSavedFilters();

    QAction *const mLockSearch;
    QAction *const mSavedFilters;
    QMenu *const mSavedFiltersMenu;
    QPointer<QAction> mFieldLock;
    QPointer<QAction> mFieldSavedFilters;
    QList<QMetaObject::Connection> mConnections;
};
} // namespace KMail
