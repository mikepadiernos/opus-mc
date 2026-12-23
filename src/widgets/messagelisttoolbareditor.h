/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "messagelisttoolbarlayout.h"

#include <QDialog>
#include <QList>

class QAction;
class QLineEdit;
class QListWidget;
class QPushButton;

namespace KMail
{
/**
 * Edits the buttons of a message-list toolbar (#237): adds any available
 * action, a separator, or a spacer; removes and reorders items; and restores
 * the default buttons. It edits a copy of the layout; the toolbar applies
 * toolBarLayout() once the user accepts. Its other settings, such as
 * placement and icon size, are kept as they are.
 */
class MessageListToolBarEditor : public QDialog
{
    Q_OBJECT
public:
    /**
     * Edits @p layout. @p available lists the actions that can be added, in the
     * order to offer them; those without an object name or text are left out.
     */
    MessageListToolBarEditor(const MessageListToolBarLayout &layout, const QList<QAction *> &available, QWidget *parent = nullptr);
    ~MessageListToolBarEditor() override;

    [[nodiscard]] MessageListToolBarLayout toolBarLayout() const;

    /** Adds the selected available action before the selected toolbar item, or at the end. */
    void addSelected();
    /** Adds @p kind, a separator or spacer, before the selected toolbar item, or at the end. */
    void addItem(MessageListToolBarLayout::ItemKind kind);
    void removeSelected();
    /** Moves the selected toolbar item by @p step, -1 up or 1 down. */
    void moveSelected(int step);
    /** Puts back the default buttons, in their default order. */
    void restoreDefaultItems();

private:
    void refresh(int currentRow);
    void updateButtons();
    [[nodiscard]] QAction *actionNamed(const QString &name) const;

    MessageListToolBarLayout mLayout;
    const QList<QAction *> mAvailable;
    QLineEdit *const mFilter;
    QListWidget *const mAvailableList;
    QListWidget *const mCurrentList;
    QPushButton *const mAdd;
    QPushButton *const mRemove;
    QPushButton *const mUp;
    QPushButton *const mDown;
};
} // namespace KMail
