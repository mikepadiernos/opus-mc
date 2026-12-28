/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <QTimer>
#include <QWidget>

class KDescendantsProxyModel;
class KMessageWidget;
class QAbstractItemModel;
class QLineEdit;
class QPushButton;
class QModelIndex;
class QStackedWidget;
class QTreeView;

namespace Akonadi
{
class ContactGroupViewer;
class ContactsFilterProxyModel;
class EntityMimeTypeFilterModel;
class ContactViewer;
class EntityTreeView;
class Monitor;
} // namespace Akonadi

namespace KMail
{
class ContactFavoritesModel;
class FolderAccordion;
class PinnedViews;
/**
 * The address book shown inside the main window when the toolbar's Contacts
 * button is chosen.
 *
 * It lists the address books in the active profile's Akonadi store, the
 * contacts and contact groups of the selected address book with a search
 * field, and the selected entry in a viewer. New Contact, New Group, Edit, and
 * Delete use KDE's contact editors and save through Akonadi, so changes apply
 * offline and are sent when the account is online again (#312). It reads the
 * same data as the separate address book application that the Address Book
 * action opens. Write Email… addresses a message to the chosen contact or
 * group, and the list's context menu copies an address or phone number
 * (#345). More imports contacts from a vCard file and exports the listed ones
 * (#347).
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

Q_SIGNALS:
    /** Asks for a new message to @p recipients, such as "Ada Lovelace <ada@example.org>". */
    void composeRequested(const QStringList &recipients);

private:
    void showEntry(const QModelIndex &index);
    /** The address book new entries go to: the chosen one when it takes them, else the first that does. */
    [[nodiscard]] Akonadi::Collection targetAddressBook() const;
    [[nodiscard]] Akonadi::Item currentEntry() const;
    void updateActions();
    void newContact();
    void newGroup();
    void editEntry();
    void deleteEntry();
    /** Asks for a message to the chosen contact, or to every member of the chosen group. */
    void writeEmail();
    void showContextMenu(const QPoint &position);
    /** Lists every contact, or the favorites, from every address book (#569). */
    void showPinned(int view);
    /** Lists the chosen address book's contacts again. */
    void leavePinned();
    void updatePinnedCounts();
    /** Marks the contact @p id as a favorite or not, and keeps the choice. */
    void setFavorite(qint64 id, bool favorite);
    /** Moves, or with @p copy copies, @p entry to @p addressBook (#22). */
    void transferEntry(const Akonadi::Item &entry, const Akonadi::Collection &addressBook, bool copy);
    void importVCard();
    void exportVCard();
    /** Finds duplicate contacts in the chosen address book and merges the ones chosen (#518). */
    void findDuplicates();
    void showInformation(const QString &message);
    void showError(const QString &message);

    Akonadi::Monitor *const mMonitor;
    Akonadi::EntityTreeView *const mAddressBookView;
    /** The address books in their column, with the accordion's headers (#556). */
    QWidget *mAddressBookColumn = nullptr;
    FolderAccordion *mAccordion = nullptr;
    /** All Contacts and Favorites above the address books (#569). */
    PinnedViews *mPinned = nullptr;
    /** The chosen address book's entries, and every address book's, for the list. */
    QAbstractItemModel *mAddressBookEntries = nullptr;
    KDescendantsProxyModel *mAllEntries = nullptr;
    Akonadi::EntityMimeTypeFilterModel *mItemModel = nullptr;
    ContactFavoritesModel *mFavorites = nullptr;
    QTimer mPinnedCountTimer;
    QLineEdit *const mSearchLine;
    QTreeView *const mContactView;
    QStackedWidget *const mViewerStack;
    Akonadi::ContactViewer *const mContactViewer;
    Akonadi::ContactGroupViewer *const mGroupViewer;
    Akonadi::ContactsFilterProxyModel *mFilterModel = nullptr;
    QPushButton *mNewContactButton = nullptr;
    QPushButton *mNewGroupButton = nullptr;
    QPushButton *mEditButton = nullptr;
    QPushButton *mWriteButton = nullptr;
    QPushButton *mDeleteButton = nullptr;
    KMessageWidget *mMessage = nullptr;
};
} // namespace KMail
