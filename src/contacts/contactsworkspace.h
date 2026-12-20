/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QWidget>

class QLineEdit;
class QModelIndex;
class QStackedWidget;
class QTreeView;

namespace Akonadi
{
class ContactGroupViewer;
class ContactsFilterProxyModel;
class ContactViewer;
class EntityTreeView;
class Monitor;
} // namespace Akonadi

namespace KMail
{
/**
 * The address book shown inside the main window when the toolbar's Contacts
 * button is chosen.
 *
 * It lists the address books in the active profile's Akonadi store, the
 * contacts and contact groups of the selected address book with a search
 * field, and the selected entry in a read-only viewer. It reads the same data
 * as the separate address book application that the Address Book action
 * opens, and it never changes a contact.
 */
class ContactsWorkspace final : public QWidget
{
    Q_OBJECT
public:
    explicit ContactsWorkspace(QWidget *parent = nullptr);
    ~ContactsWorkspace() override;

    /** Moves keyboard focus to the address book list, the workspace's primary
     * column. */
    void focusPrimaryColumn();

private:
    void showEntry(const QModelIndex &index);

    Akonadi::Monitor *const mMonitor;
    Akonadi::EntityTreeView *const mAddressBookView;
    QLineEdit *const mSearchLine;
    QTreeView *const mContactView;
    QStackedWidget *const mViewerStack;
    Akonadi::ContactViewer *const mContactViewer;
    Akonadi::ContactGroupViewer *const mGroupViewer;
    Akonadi::ContactsFilterProxyModel *mFilterModel = nullptr;
};
} // namespace KMail
