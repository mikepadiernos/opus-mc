/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactsworkspace.h"
#include "widgets/columnnavigator.h"

#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ContactGroupViewer>
#include <Akonadi/ContactViewer>
#include <Akonadi/ContactsFilterProxyModel>
#include <Akonadi/ContactsTreeModel>
#include <Akonadi/EntityMimeTypeFilterModel>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/EntityTreeView>
#include <Akonadi/Item>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/Monitor>
#include <Akonadi/SelectionProxyModel>
#include <KContacts/Addressee>
#include <KContacts/ContactGroup>
#include <KLocalizedString>
#include <QHeaderView>
#include <QLineEdit>
#include <QSplitter>
#include <QStackedWidget>
#include <QTreeView>
#include <QVBoxLayout>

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
    });

    mContactViewer->setObjectName(u"contactsContactViewer"_s);
    mGroupViewer->setObjectName(u"contactsGroupViewer"_s);
    mViewerStack->addWidget(mContactViewer);
    mViewerStack->addWidget(mGroupViewer);

    auto listColumn = new QWidget(this);
    auto listLayout = new QVBoxLayout(listColumn);
    listLayout->setContentsMargins({});
    listLayout->addWidget(mSearchLine);
    listLayout->addWidget(mContactView);

    auto splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setObjectName(u"contactsSplitter"_s);
    splitter->addWidget(mAddressBookView);
    splitter->addWidget(listColumn);
    splitter->addWidget(mViewerStack);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setStretchFactor(2, 3);

    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->addWidget(splitter);

    // Address books > contacts > viewer, for Left and Right (roadmap M00 item 7).
    auto navigator = new KMail::ColumnNavigator(this);
    navigator->setColumns({
        {mAddressBookView, {}},
        {listColumn,
         [this]() {
             mContactView->setFocus(Qt::OtherFocusReason);
         }},
        {mViewerStack,
         [this]() {
             mViewerStack->currentWidget()->setFocus(Qt::OtherFocusReason);
         }},
    });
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
} // namespace KMail

#include "moc_contactsworkspace.cpp"
