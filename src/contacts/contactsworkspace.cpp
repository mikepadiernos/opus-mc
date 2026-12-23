/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactsworkspace.h"
#include "widgets/columnnavigator.h"

#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ContactEditorDialog>
#include <Akonadi/ContactGroupEditorDialog>
#include <Akonadi/ContactGroupViewer>
#include <Akonadi/ContactViewer>
#include <Akonadi/ContactsFilterProxyModel>
#include <Akonadi/ContactsTreeModel>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/EntityTreeView>
#include <Akonadi/Item>
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/Monitor>
#include <Akonadi/SelectionProxyModel>
#include <KContacts/Addressee>
#include <KContacts/ContactGroup>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KStandardGuiItem>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSplitter>
#include <QStackedWidget>
#include <QTreeView>
#include <QVBoxLayout>

#include <functional>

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
    mAddressBookView->setObjectName(u"contactsAddressBookView"_s);
    mAddressBookView->setAccessibleName(i18nc("@info:whatsthis", "Address books"));
    mAddressBookView->setModel(addressBookModel);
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
    listLayout->addLayout(newRow);

    auto viewerColumn = new QWidget(this);
    auto viewerLayout = new QVBoxLayout(viewerColumn);
    viewerLayout->setContentsMargins({});
    viewerLayout->addWidget(mViewerStack, 1);
    auto changeRow = new QHBoxLayout;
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
    const std::function<Akonadi::Collection(const QModelIndex &)> first = [&](const QModelIndex &parent) -> Akonadi::Collection {
        for (int row = 0; row < model->rowCount(parent); ++row) {
            const QModelIndex index = model->index(row, 0, parent);
            const auto collection = index.data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
            if (takesEntries(collection)) {
                return collection;
            }
            if (const Akonadi::Collection found = first(index); found.isValid()) {
                return found;
            }
        }
        return {};
    };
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
    mMessage->setText(message);
    mMessage->animatedShow();
}
} // namespace KMail

#include "moc_contactsworkspace.cpp"
