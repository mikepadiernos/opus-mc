/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactsworkspace.h"
#include "accounts/localfirstproxymodel.h"
#include "accounts/localsources.h"
#include "contactdestinations.h"
#include "contacthandoffs.h"
#include "vcardtransfer.h"
#include "widgets/columnnavigator.h"

#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ContactEditorDialog>
#include <Akonadi/ContactGroupEditorDialog>
#include <Akonadi/ContactGroupExpandJob>
#include <Akonadi/ContactGroupViewer>
#include <Akonadi/ContactViewer>
#include <Akonadi/ContactsFilterProxyModel>
#include <Akonadi/ContactsTreeModel>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/EntityTreeView>
#include <Akonadi/Item>
#include <Akonadi/ItemCopyJob>
#include <Akonadi/ItemCreateJob>
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemMoveJob>
#include <Akonadi/Monitor>
#include <Akonadi/SelectionProxyModel>
#include <KContacts/Addressee>
#include <KContacts/ContactGroup>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KStandardGuiItem>
#include <QClipboard>
#include <QFile>
#include <QFileDialog>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QSaveFile>
#include <QSplitter>
#include <QStackedWidget>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <functional>
#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
ContactsWorkspace::ContactsWorkspace(QWidget *parent)
    : QWidget(parent)
    , mMonitor(new Akonadi::Monitor(this))
    , mAddressBookView(new Akonadi::EntityTreeView(this))
    , mSearchLine(new QLineEdit(this))
    , mContactView(new QTreeView(this))
    , mViewerStack(new QStackedWidget(this))
    , mContactViewer(new Akonadi::ContactViewer(this))
    , mGroupViewer(new Akonadi::ContactGroupViewer(this))
{
    setObjectName(u"contactsWorkspace"_s);

    mMonitor->setObjectName(u"contactsWorkspaceMonitor"_s);
    mMonitor->setMimeTypeMonitored(KContacts::Addressee::mimeType());
    mMonitor->setMimeTypeMonitored(KContacts::ContactGroup::mimeType());
    mMonitor->fetchCollection(true);
    mMonitor->itemFetchScope().fetchFullPayload(true);
    mMonitor->itemFetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::All);

    auto treeModel = new Akonadi::ContactsTreeModel(mMonitor, this);
    treeModel->setColumns({Akonadi::ContactsTreeModel::FullName, Akonadi::ContactsTreeModel::AllEmails});

    // Address books: collections only.
    auto addressBookModel = new Akonadi::EntityMimeTypeFilterModel(this);
    addressBookModel->setSourceModel(treeModel);
    addressBookModel->addMimeTypeInclusionFilter(Akonadi::Collection::mimeType());
    addressBookModel->setHeaderGroup(Akonadi::EntityTreeModel::CollectionTreeHeaders);
    // Local Address Book first, as Local Folders is in Mail (#456).
    auto localFirst = new LocalFirstProxyModel(this);
    localFirst->setSourceModel(addressBookModel);
    localFirst->setLocalResource(LocalSources::identifier(LocalSources::Kind::AddressBook));
    connect(LocalSources::self(), &LocalSources::ready, localFirst, [localFirst](LocalSources::Kind kind, const QString &identifier) {
        if (kind == LocalSources::Kind::AddressBook) {
            localFirst->setLocalResource(identifier);
        }
    });
    mAddressBookView->setObjectName(u"contactsAddressBookView"_s);
    mAddressBookView->setAccessibleName(i18nc("@info:whatsthis", "Address books"));
    mAddressBookView->setModel(localFirst);
    mAddressBookView->header()->setVisible(false);

    // Contacts and groups of the selected address book, filtered by the search
    // line.
    auto selectionModel = new Akonadi::SelectionProxyModel(mAddressBookView->selectionModel(), this);
    selectionModel->setSourceModel(treeModel);
    selectionModel->setFilterBehavior(KSelectionProxyModel::ChildrenOfExactSelection);
    auto itemModel = new Akonadi::EntityMimeTypeFilterModel(this);
    itemModel->setSourceModel(selectionModel);
    itemModel->addMimeTypeExclusionFilter(Akonadi::Collection::mimeType());
    itemModel->setHeaderGroup(Akonadi::EntityTreeModel::ItemListHeaders);
    mFilterModel = new Akonadi::ContactsFilterProxyModel(this);
    mFilterModel->setSourceModel(itemModel);

    mSearchLine->setObjectName(u"contactsSearchLine"_s);
    mSearchLine->setPlaceholderText(i18nc("@info:placeholder", "Search contacts…"));
    mSearchLine->setClearButtonEnabled(true);
    connect(mSearchLine, &QLineEdit::textChanged, mFilterModel, &Akonadi::ContactsFilterProxyModel::setFilterString);

    mContactView->setObjectName(u"contactsListView"_s);
    mContactView->setAccessibleName(i18nc("@info:whatsthis", "Contacts"));
    mContactView->setModel(mFilterModel);
    mContactView->setRootIsDecorated(false);
    mContactView->setUniformRowHeights(true);
    mContactView->setSortingEnabled(true);
    mContactView->sortByColumn(0, Qt::AscendingOrder);
    connect(mContactView->selectionModel(), &QItemSelectionModel::currentChanged, this, [this](const QModelIndex &current) {
        showEntry(current);
        updateActions();
    });
    connect(mAddressBookView->selectionModel(), &QItemSelectionModel::currentChanged, this, &ContactsWorkspace::updateActions);
    connect(mContactView, &QTreeView::doubleClicked, this, [this]() {
        if (mEditButton->isEnabled()) {
            editEntry();
        }
    });

    mContactViewer->setObjectName(u"contactsContactViewer"_s);
    mGroupViewer->setObjectName(u"contactsGroupViewer"_s);
    mViewerStack->addWidget(mContactViewer);
    mViewerStack->addWidget(mGroupViewer);

    // Changes are saved through Akonadi, so they apply offline and are sent when the account is online.
    mNewContactButton = new QPushButton(QIcon::fromTheme(u"contact-new-symbolic"_s), i18nc("@action:button", "New Contact…"), this);
    mNewGroupButton = new QPushButton(QIcon::fromTheme(u"user-group-new-symbolic"_s), i18nc("@action:button", "New Group…"), this);
    mWriteButton = new QPushButton(QIcon::fromTheme(u"mail-message-new-symbolic"_s), i18nc("@action:button", "Write Email…"), this);
    mWriteButton->setObjectName(u"contactsWriteEmail"_s);
    connect(mWriteButton, &QPushButton::clicked, this, &ContactsWorkspace::writeEmail);
    mContactView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(mContactView, &QWidget::customContextMenuRequested, this, &ContactsWorkspace::showContextMenu);
    mEditButton = new QPushButton(QIcon::fromTheme(u"document-edit-symbolic"_s), i18nc("@action:button", "Edit…"), this);
    mDeleteButton = new QPushButton(QIcon::fromTheme(u"edit-delete-symbolic"_s), i18nc("@action:button", "Delete…"), this);
    mNewContactButton->setObjectName(u"contactsNewContact"_s);
    mNewGroupButton->setObjectName(u"contactsNewGroup"_s);
    mEditButton->setObjectName(u"contactsEdit"_s);
    mDeleteButton->setObjectName(u"contactsDelete"_s);
    connect(mNewContactButton, &QPushButton::clicked, this, &ContactsWorkspace::newContact);
    connect(mNewGroupButton, &QPushButton::clicked, this, &ContactsWorkspace::newGroup);
    connect(mEditButton, &QPushButton::clicked, this, &ContactsWorkspace::editEntry);
    connect(mDeleteButton, &QPushButton::clicked, this, &ContactsWorkspace::deleteEntry);
    mMessage = new KMessageWidget(this);
    mMessage->setObjectName(u"contactsMessage"_s);
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setWordWrap(true);
    mMessage->hide();

    auto listColumn = new QWidget(this);
    auto listLayout = new QVBoxLayout(listColumn);
    listLayout->setContentsMargins({});
    listLayout->addWidget(mSearchLine);
    listLayout->addWidget(mContactView);
    auto newRow = new QHBoxLayout;
    newRow->addWidget(mNewContactButton);
    newRow->addWidget(mNewGroupButton);
    newRow->addStretch(1);
    auto moreButton = new QToolButton(this);
    moreButton->setObjectName(u"contactsMore"_s);
    moreButton->setIcon(QIcon::fromTheme(u"overflow-menu-symbolic"_s));
    moreButton->setText(i18nc("@action:button", "More"));
    moreButton->setToolTip(i18nc("@info:tooltip", "Import and export contacts"));
    moreButton->setAutoRaise(true);
    moreButton->setPopupMode(QToolButton::InstantPopup);
    auto moreMenu = new QMenu(moreButton);
    moreMenu->addAction(QIcon::fromTheme(u"document-import-symbolic"_s), i18nc("@action:inmenu", "Import vCard…"), this, &ContactsWorkspace::importVCard);
    moreMenu->addAction(QIcon::fromTheme(u"document-export-symbolic"_s), i18nc("@action:inmenu", "Export vCard…"), this, &ContactsWorkspace::exportVCard);
    moreButton->setMenu(moreMenu);
    newRow->addWidget(moreButton);
    listLayout->addLayout(newRow);

    auto viewerColumn = new QWidget(this);
    auto viewerLayout = new QVBoxLayout(viewerColumn);
    viewerLayout->setContentsMargins({});
    viewerLayout->addWidget(mViewerStack, 1);
    auto changeRow = new QHBoxLayout;
    changeRow->addWidget(mWriteButton);
    changeRow->addWidget(mEditButton);
    changeRow->addWidget(mDeleteButton);
    changeRow->addStretch(1);
    viewerLayout->addLayout(changeRow);

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"contactsSplitter"_s);
    splitter->addWidget(mAddressBookView);
    splitter->addWidget(listColumn);
    splitter->addWidget(viewerColumn);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setStretchFactor(2, 3);

    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(mMessage);
    layout->addWidget(splitter, 1);

    // Address books > contacts > viewer, for Left and Right (roadmap M00 item 7).
    auto navigator = new KMail::ColumnNavigator(this);
    navigator->setColumns({
        {mAddressBookView, {}},
        {listColumn,
         [this]() {
             mContactView->setFocus(Qt::OtherFocusReason);
         }},
        {viewerColumn,
         [this]() {
             mViewerStack->currentWidget()->setFocus(Qt::OtherFocusReason);
         }},
    });
    updateActions();
    // New contacts go to Local Address Book when no other address book is chosen (#373).
    LocalSources::self()->ensure(LocalSources::Kind::AddressBook);
}

ContactsWorkspace::~ContactsWorkspace() = default;

void ContactsWorkspace::focusPrimaryColumn()
{
    mAddressBookView->setFocus(Qt::ShortcutFocusReason);
}

void ContactsWorkspace::showEntry(const QModelIndex &index)
{
    const auto item = index.data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
    if (item.hasPayload<KContacts::ContactGroup>()) {
        mGroupViewer->setContactGroup(item);
        mViewerStack->setCurrentWidget(mGroupViewer);
    } else {
        // An invalid item clears the viewer when the selection is emptied.
        mContactViewer->setContact(item);
        mViewerStack->setCurrentWidget(mContactViewer);
    }
}
Akonadi::Collection ContactsWorkspace::targetAddressBook() const
{
    const auto takesEntries = [](const Akonadi::Collection &collection) {
        return collection.isValid() && (collection.rights() & Akonadi::Collection::CanCreateItem)
            && (collection.contentMimeTypes().contains(KContacts::Addressee::mimeType())
                || collection.contentMimeTypes().contains(KContacts::ContactGroup::mimeType()));
    };
    const auto chosen = mAddressBookView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    if (takesEntries(chosen)) {
        return chosen;
    }
    const QAbstractItemModel *model = mAddressBookView->model();
    // Local Address Book first (#373), then the first address book that takes entries.
    const QString local = LocalSources::identifier(LocalSources::Kind::AddressBook);
    bool localOnly = !local.isEmpty();
    const std::function<Akonadi::Collection(const QModelIndex &)> first = [&](const QModelIndex &parent) -> Akonadi::Collection {
        for (int row = 0; row < model->rowCount(parent); ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (takesEntries(collection) && (!localOnly || collection.resource() == local)) {
                return collection;
            }
            if (const Akonadi::Collection found = first(index); found.isValid()) {
                return found;
            }
        }
        return {};
    };
    if (const Akonadi::Collection found = first({}); found.isValid()) {
        return found;
    }
    localOnly = false;
    return first({});
}

Akonadi::Item ContactsWorkspace::currentEntry() const
{
    return mContactView->currentIndex().data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
}

void ContactsWorkspace::updateActions()
{
    const bool canAdd = targetAddressBook().isValid();
    mNewContactButton->setEnabled(canAdd);
    mNewGroupButton->setEnabled(canAdd);
    const Akonadi::Item entry = currentEntry();
    // The entry's own address book decides whether it can change.
    const auto parent = mContactView->currentIndex().data(Akonadi::EntityTreeModel::ParentCollectionRole).value<Akonadi::Collection>();
    const Akonadi::Collection::Rights rights = parent.isValid() ? parent.rights() : Akonadi::Collection::AllRights;
    mEditButton->setEnabled(entry.isValid() && (rights & Akonadi::Collection::CanChangeItem));
    mDeleteButton->setEnabled(entry.isValid() && (rights & Akonadi::Collection::CanDeleteItem));
    bool canWrite = false;
    if (entry.hasPayload<KContacts::Addressee>()) {
        canWrite = !entry.payload<KContacts::Addressee>().preferredEmail().isEmpty();
    } else if (entry.hasPayload<KContacts::ContactGroup>()) {
        canWrite = entry.payload<KContacts::ContactGroup>().count() > 0;
    }
    mWriteButton->setEnabled(canWrite);
}

void ContactsWorkspace::writeEmail()
{
    const Akonadi::Item entry = currentEntry();
    if (entry.hasPayload<KContacts::Addressee>()) {
        if (const QString recipient = ContactHandoffs::emailRecipient(entry.payload<KContacts::Addressee>()); !recipient.isEmpty()) {
            Q_EMIT composeRequested({recipient});
        }
        return;
    }
    if (!entry.hasPayload<KContacts::ContactGroup>()) {
        return;
    }
    // Members may be contacts kept elsewhere; they are looked up in the local copy.
    auto job = new Akonadi::ContactGroupExpandJob(entry.payload<KContacts::ContactGroup>(), this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "The group's members could not be read: %1", job->errorString()));
            return;
        }
        QStringList recipients;
        const KContacts::Addressee::List members = job->contacts();
        for (const KContacts::Addressee &member : members) {
            if (const QString recipient = ContactHandoffs::emailRecipient(member); !recipient.isEmpty() && !recipients.contains(recipient)) {
                recipients.append(recipient);
            }
        }
        if (recipients.isEmpty()) {
            showError(i18nc("@info", "No one in this group has an email address."));
            return;
        }
        Q_EMIT composeRequested(recipients);
    });
    job->start();
}

void ContactsWorkspace::showContextMenu(const QPoint &position)
{
    const QModelIndex index = mContactView->indexAt(position);
    if (!index.isValid()) {
        return;
    }
    mContactView->setCurrentIndex(index);
    const Akonadi::Item entry = currentEntry();
    QMenu menu(this);
    QAction *write = menu.addAction(mWriteButton->icon(), mWriteButton->text(), this, &ContactsWorkspace::writeEmail);
    write->setEnabled(mWriteButton->isEnabled());
    if (entry.hasPayload<KContacts::Addressee>()) {
        const auto contact = entry.payload<KContacts::Addressee>();
        const QString address = ContactHandoffs::emailRecipient(contact);
        QAction *copyAddress = menu.addAction(QIcon::fromTheme(u"edit-copy-symbolic"_s), i18nc("@action:inmenu", "Copy Email Address"), this, [address]() {
            QGuiApplication::clipboard()->setText(address);
        });
        copyAddress->setEnabled(!address.isEmpty());
        const QString phone = ContactHandoffs::phoneNumber(contact);
        QAction *copyPhone = menu.addAction(QIcon::fromTheme(u"edit-copy-symbolic"_s), i18nc("@action:inmenu", "Copy Phone Number"), this, [phone]() {
            QGuiApplication::clipboard()->setText(phone);
        });
        copyPhone->setEnabled(!phone.isEmpty());
    }
    menu.addSeparator();
    QAction *edit = menu.addAction(mEditButton->icon(), mEditButton->text(), this, &ContactsWorkspace::editEntry);
    edit->setEnabled(mEditButton->isEnabled());
    QAction *remove = menu.addAction(mDeleteButton->icon(), mDeleteButton->text(), this, &ContactsWorkspace::deleteEntry);
    remove->setEnabled(mDeleteButton->isEnabled());

    // Other address books that take this kind of entry (#22).
    const Akonadi::Collection::Id sourceId = entry.parentCollection().id();
    const QList<ContactDestinations::Destination> destinations = ContactDestinations::forEntry(mAddressBookView->model(), sourceId, entry.mimeType());
    if (entry.isValid() && !destinations.isEmpty()) {
        menu.addSeparator();
        const auto source = Akonadi::EntityTreeModel::modelIndexForCollection(mAddressBookView->model(), Akonadi::Collection(sourceId))
                                .data(Akonadi::EntityTreeModel::CollectionRole)
                                .value<Akonadi::Collection>();
        const auto addTargets = [this, &entry, &destinations](QMenu *submenu, bool copy) {
            for (const ContactDestinations::Destination &destination : destinations) {
                const Akonadi::Collection target = destination.collection;
                submenu->addAction(QIcon::fromTheme(u"view-pim-contacts-symbolic"_s), destination.label, this, [this, entry, target, copy]() {
                    transferEntry(entry, target, copy);
                });
            }
        };
        if (ContactDestinations::canMoveOutOf(source)) {
            addTargets(menu.addMenu(QIcon::fromTheme(u"go-jump-symbolic"_s), i18nc("@action:inmenu", "Move To")), false);
        }
        addTargets(menu.addMenu(QIcon::fromTheme(u"edit-copy-symbolic"_s), i18nc("@action:inmenu", "Copy To")), true);
    }
    menu.exec(mContactView->viewport()->mapToGlobal(position));
}

void ContactsWorkspace::transferEntry(const Akonadi::Item &entry, const Akonadi::Collection &addressBook, bool copy)
{
    KJob *job = copy ? static_cast<KJob *>(new Akonadi::ItemCopyJob(entry, addressBook, this))
                     : static_cast<KJob *>(new Akonadi::ItemMoveJob(entry, addressBook, this));
    connect(job, &KJob::result, this, [this, job, copy]() {
        if (job->error()) {
            showError(copy ? i18nc("@info %1 is the error message", "The contact could not be copied: %1", job->errorString())
                           : i18nc("@info %1 is the error message", "The contact could not be moved: %1", job->errorString()));
        }
    });
}

void ContactsWorkspace::newContact()
{
    QPointer<Akonadi::ContactEditorDialog> dialog = new Akonadi::ContactEditorDialog(Akonadi::ContactEditorDialog::CreateMode, this);
    dialog->setDefaultAddressBook(targetAddressBook());
    connect(dialog.data(), &Akonadi::ContactEditorDialog::error, this, &ContactsWorkspace::showError);
    dialog->exec();
    delete dialog;
}

void ContactsWorkspace::newGroup()
{
    QPointer<Akonadi::ContactGroupEditorDialog> dialog = new Akonadi::ContactGroupEditorDialog(Akonadi::ContactGroupEditorDialog::CreateMode, this);
    dialog->setDefaultAddressBook(targetAddressBook());
    dialog->exec();
    delete dialog;
}

void ContactsWorkspace::editEntry()
{
    const Akonadi::Item entry = currentEntry();
    if (!entry.isValid()) {
        return;
    }
    if (entry.hasPayload<KContacts::ContactGroup>()) {
        QPointer<Akonadi::ContactGroupEditorDialog> dialog = new Akonadi::ContactGroupEditorDialog(Akonadi::ContactGroupEditorDialog::EditMode, this);
        dialog->setContactGroup(entry);
        dialog->exec();
        delete dialog;
        return;
    }
    QPointer<Akonadi::ContactEditorDialog> dialog = new Akonadi::ContactEditorDialog(Akonadi::ContactEditorDialog::EditMode, this);
    connect(dialog.data(), &Akonadi::ContactEditorDialog::error, this, &ContactsWorkspace::showError);
    dialog->setContact(entry);
    dialog->exec();
    delete dialog;
}

void ContactsWorkspace::deleteEntry()
{
    const Akonadi::Item entry = currentEntry();
    if (!entry.isValid()) {
        return;
    }
    const QString name = mContactView->currentIndex().siblingAtColumn(0).data(Qt::DisplayRole).toString();
    if (KMessageBox::warningContinueCancel(this,
                                           i18nc("@info %1 is a contact or group name", "Delete “%1”?", name),
                                           i18nc("@title:window", "Delete Contact"),
                                           KStandardGuiItem::del())
        != KMessageBox::Continue) {
        return;
    }
    auto job = new Akonadi::ItemDeleteJob(entry, this);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            showError(i18nc("@info %1 is the error message", "The entry could not be deleted: %1", job->errorString()));
        }
    });
}

void ContactsWorkspace::showError(const QString &message)
{
    mMessage->setMessageType(KMessageWidget::Error);
    mMessage->setText(message);
    mMessage->animatedShow();
}

void ContactsWorkspace::showInformation(const QString &message)
{
    mMessage->setMessageType(KMessageWidget::Information);
    mMessage->setText(message);
    mMessage->animatedShow();
}

void ContactsWorkspace::importVCard()
{
    const Akonadi::Collection target = targetAddressBook();
    if (!target.isValid()) {
        showError(i18nc("@info", "There is no address book to import into yet. Add one in Application > Accounts…, or wait for the local copy to load."));
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this,
                                                      i18nc("@title:window", "Import vCard"),
                                                      QString(),
                                                      i18nc("@item:inlistbox file type", "vCard files (*.vcf *.vcard)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        showError(i18nc("@info %1 is a file name, %2 the error", "“%1” could not be read: %2", path, file.errorString()));
        return;
    }
    const VCardTransfer::Parsed parsed = VCardTransfer::parse(file.readAll());
    if (parsed.contacts.isEmpty()) {
        showError(i18nc("@info %1 is a file name", "No contacts were found in “%1”.", path));
        return;
    }
    // Saved on this computer at once and sent to the account when it is online.
    struct Progress {
        int remaining = 0;
        int added = 0;
        int failed = 0;
    };
    auto progress = std::make_shared<Progress>();
    progress->remaining = int(parsed.contacts.size());
    const int skipped = parsed.skipped;
    const QString name = target.displayName();
    for (const KContacts::Addressee &contact : parsed.contacts) {
        Akonadi::Item item(KContacts::Addressee::mimeType());
        item.setPayload<KContacts::Addressee>(contact);
        auto job = new Akonadi::ItemCreateJob(item, target, this);
        connect(job, &KJob::result, this, [this, job, progress, skipped, name]() {
            (job->error() ? progress->failed : progress->added) += 1;
            if (--progress->remaining > 0) {
                return;
            }
            const QString added = i18ncp("@info", "Imported 1 contact into %2.", "Imported %1 contacts into %2.", progress->added, name);
            const int notImported = progress->failed + skipped;
            if (notImported > 0) {
                showError(added + u' ' + i18ncp("@info", "1 entry could not be imported.", "%1 entries could not be imported.", notImported));
            } else {
                showInformation(added);
            }
        });
    }
}

void ContactsWorkspace::exportVCard()
{
    KContacts::Addressee::List contacts;
    for (int row = 0, rows = mFilterModel->rowCount(); row < rows; ++row) {
        const auto item = mFilterModel->index(row, 0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (item.hasPayload<KContacts::Addressee>()) {
            contacts.append(item.payload<KContacts::Addressee>());
        }
    }
    if (contacts.isEmpty()) {
        showError(i18nc("@info", "There are no contacts in the list to export."));
        return;
    }
    const auto book = mAddressBookView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    const QString suggested = (book.isValid() ? book.displayName() : i18nc("@item default file name", "contacts")) + u".vcf"_s;
    const QString path = QFileDialog::getSaveFileName(this,
                                                      i18nc("@title:window", "Export vCard"),
                                                      suggested,
                                                      i18nc("@item:inlistbox file type", "vCard files (*.vcf *.vcard)"));
    if (path.isEmpty()) {
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(VCardTransfer::write(contacts)) < 0 || !file.commit()) {
        showError(i18nc("@info %1 is a file name, %2 the error", "“%1” could not be written: %2", path, file.errorString()));
        return;
    }
    showInformation(i18ncp("@info", "Exported 1 contact.", "Exported %1 contacts.", contacts.size()));
}
} // namespace KMail

#include "moc_contactsworkspace.cpp"
