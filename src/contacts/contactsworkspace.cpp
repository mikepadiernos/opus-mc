/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "contactsworkspace.h"
#include "accounts/localfirstproxymodel.h"
#include "accounts/localsources.h"
#include "contactdestinations.h"
#include "contactduplicates.h"
#include "contactfavorites.h"
#include "contacthandoffs.h"
#include "duplicatesdialog.h"
#include "vcardtransfer.h"
#include "widgets/columnnavigator.h"
#include "widgets/featureaccordion.h"
#include "widgets/pinnedviews.h"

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
#include <Akonadi/ItemModifyJob>
#include <Akonadi/ItemMoveJob>
#include <Akonadi/Monitor>
#include <Akonadi/SelectionProxyModel>
#include <KConfigGroup>
#include <KContacts/Addressee>
#include <KContacts/ContactGroup>
#include <KDescendantsProxyModel>
#include <KGuiItem>
#include <KLocalizedString>
#include <KMessageBox>
#include <KMessageWidget>
#include <KSharedConfig>
#include <KStandardGuiItem>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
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
#include <QStandardPaths>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace KMail
{
namespace
{
/** The pinned views above the address books (#569). */
constexpr int contactsPinnedAll = 0;
constexpr int contactsPinnedFavorites = 1;
}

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
    // One account at a time under its header, as in Mail (#556); before the contacts follow its selection.
    mAddressBookColumn = FeatureAccordion::column(mAddressBookView, this);
    mAccordion = FeatureAccordion::install(mAddressBookView, FeatureAccordion::Kind::AddressBooks, u"AddressBookAccordion"_s);

    // Contacts and groups of the selected address book, filtered by the search
    // line.
    auto selectionModel = new Akonadi::SelectionProxyModel(mAddressBookView->selectionModel(), this);
    selectionModel->setSourceModel(treeModel);
    selectionModel->setFilterBehavior(KSelectionProxyModel::ChildrenOfExactSelection);
    mAddressBookEntries = selectionModel;
    mItemModel = new Akonadi::EntityMimeTypeFilterModel(this);
    mItemModel->setSourceModel(selectionModel);
    mItemModel->addMimeTypeExclusionFilter(Akonadi::Collection::mimeType());
    mItemModel->setHeaderGroup(Akonadi::EntityTreeModel::ItemListHeaders);
    // Favorites show a star, and the pinned Favorites lists only them (#569).
    mFavorites = new ContactFavoritesModel(this);
    {
        const QList<qint64> favorites = KSharedConfig::openConfig()->group(u"Contacts"_s).readEntry("Favorites", QList<qint64>());
        mFavorites->setFavorites(QSet<qint64>(favorites.cbegin(), favorites.cend()));
    }
    mFavorites->setSourceModel(mItemModel);
    mFilterModel = new Akonadi::ContactsFilterProxyModel(this);
    mFilterModel->setSourceModel(mFavorites);

    // Pinned views above the address books (#569): every contact, and the favorites.
    mAllEntries = new KDescendantsProxyModel(this);
    mAllEntries->setSourceModel(treeModel);
    mPinned = new PinnedViews(mAddressBookColumn);
    mPinned->setObjectName(u"contactsPinnedViews"_s);
    mPinned->setAccessibleName(i18nc("@info:whatsthis", "Contact views"));
    mPinned->addView(contactsPinnedAll,
                     QIcon::fromTheme(u"view-pim-contacts-symbolic"_s),
                     i18nc("@item pinned contacts view", "All Contacts"),
                     i18nc("@info:tooltip", "The contacts and groups of every address book"));
    mPinned->addView(contactsPinnedFavorites,
                     QIcon::fromTheme(u"starred-symbolic"_s),
                     i18nc("@item pinned contacts view", "Favorites"),
                     i18nc("@info:tooltip", "The contacts you marked as favorites"));
    static_cast<QBoxLayout *>(mAddressBookColumn->layout())->insertWidget(0, mPinned);
    mPinned->continueInto(mAccordion, mAddressBookView);
    connect(mPinned, &PinnedViews::chosen, this, &ContactsWorkspace::showPinned);
    // Choosing an address book, even the one chosen before, lists its contacts again.
    connect(mAddressBookView->selectionModel(), &QItemSelectionModel::currentChanged, this, &ContactsWorkspace::leavePinned);
    connect(mAddressBookView, &QAbstractItemView::clicked, this, &ContactsWorkspace::leavePinned);
    mPinnedCountTimer.setSingleShot(true);
    mPinnedCountTimer.setInterval(200);
    connect(&mPinnedCountTimer, &QTimer::timeout, this, &ContactsWorkspace::updatePinnedCounts);
    connect(mAllEntries, &QAbstractItemModel::rowsInserted, &mPinnedCountTimer, qOverload<>(&QTimer::start));
    connect(mAllEntries, &QAbstractItemModel::rowsRemoved, &mPinnedCountTimer, qOverload<>(&QTimer::start));
    connect(mAllEntries, &QAbstractItemModel::modelReset, &mPinnedCountTimer, qOverload<>(&QTimer::start));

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
    moreButton->setToolTip(i18nc("@info:tooltip", "Import, export, and find duplicate contacts"));
    moreButton->setAutoRaise(true);
    moreButton->setPopupMode(QToolButton::InstantPopup);
    auto moreMenu = new QMenu(moreButton);
    moreMenu->addAction(QIcon::fromTheme(u"document-import-symbolic"_s), i18nc("@action:inmenu", "Import vCard…"), this, &ContactsWorkspace::importVCard);
    moreMenu->addAction(QIcon::fromTheme(u"document-export-symbolic"_s), i18nc("@action:inmenu", "Export vCard…"), this, &ContactsWorkspace::exportVCard);
    moreMenu->addSeparator();
    moreMenu->addAction(QIcon::fromTheme(u"edit-find-symbolic"_s), i18nc("@action:inmenu", "Find Duplicates…"), this, &ContactsWorkspace::findDuplicates);
    moreMenu->addSeparator();
    moreMenu->addAction(FeatureAccordion::toggleAction(mAccordion, FeatureAccordion::Kind::AddressBooks, this));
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
    splitter->addWidget(mAddressBookColumn);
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
    // Space in the address books starts a contact; Enter on a contact shows it in the viewer (#540).
    navigator->setColumns({
        {mAddressBookColumn,
         [this]() {
             mAddressBookView->setFocus(Qt::OtherFocusReason);
         },
         {},
         [this](QWidget *) {
             if (!mNewContactButton->isEnabled()) {
                 return false;
             }
             newContact();
             return true;
         }},
        {listColumn,
         [this]() {
             mContactView->setFocus(Qt::OtherFocusReason);
         },
         [this](QWidget *target) {
             if (target != mContactView || !currentEntry().isValid()) {
                 return false;
             }
             mViewerStack->currentWidget()->setFocus(Qt::OtherFocusReason);
             return true;
         }},
        {viewerColumn,
         [this]() {
             mViewerStack->currentWidget()->setFocus(Qt::OtherFocusReason);
         }},
    });
    // Names for one column at a time, above the columns (#562).
    navigator->setTitles({i18nc("@title:column", "Address Books"), i18nc("@title:column", "Contacts"), i18nc("@title:column", "Contact")});
    layout->insertWidget(layout->indexOf(splitter), navigator->pathBar(this));
    updateActions();
    // Say what is missing when Local Address Book can't be made (#612).
    connect(LocalSources::self(), &LocalSources::failed, this, [this](LocalSources::Kind kind, const QString &message) {
        if (kind == LocalSources::Kind::AddressBook) {
            showError(message);
        }
    });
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

void ContactsWorkspace::showPinned(int view)
{
    if (mItemModel->sourceModel() != mAllEntries) {
        mItemModel->setSourceModel(mAllEntries);
    }
    mFavorites->setOnlyFavorites(view == contactsPinnedFavorites);
}

void ContactsWorkspace::leavePinned()
{
    if (mPinned->chosenView() < 0 && mItemModel->sourceModel() == mAddressBookEntries) {
        return;
    }
    mPinned->choose(-1);
    mFavorites->setOnlyFavorites(false);
    if (mItemModel->sourceModel() != mAddressBookEntries) {
        mItemModel->setSourceModel(mAddressBookEntries);
    }
}

void ContactsWorkspace::updatePinnedCounts()
{
    mPinned->setCount(contactsPinnedAll, ContactFavoritesModel::count(mAllEntries, mFavorites->favorites(), false));
    mPinned->setCount(contactsPinnedFavorites, ContactFavoritesModel::count(mAllEntries, mFavorites->favorites(), true));
}

void ContactsWorkspace::setFavorite(qint64 id, bool favorite)
{
    QSet<qint64> favorites = mFavorites->favorites();
    if (favorite) {
        favorites.insert(id);
    } else {
        favorites.remove(id);
    }
    mFavorites->setFavorites(favorites);
    QList<qint64> kept(favorites.cbegin(), favorites.cend());
    std::sort(kept.begin(), kept.end());
    KConfigGroup group = KSharedConfig::openConfig()->group(u"Contacts"_s);
    group.writeEntry("Favorites", kept);
    updatePinnedCounts();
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
    // Add to or Remove from Favorites (#569).
    if (entry.isValid()) {
        const bool favorite = mFavorites->favorites().contains(entry.id());
        QAction *star = favorite ? menu.addAction(QIcon::fromTheme(u"non-starred-symbolic"_s), i18nc("@action:inmenu", "Remove from Favorites"))
                                 : menu.addAction(QIcon::fromTheme(u"starred-symbolic"_s), i18nc("@action:inmenu", "Add to Favorites"));
        star->setObjectName(u"contactFavorite"_s);
        const qint64 id = entry.id();
        connect(star, &QAction::triggered, this, [this, id, favorite]() {
            setFavorite(id, !favorite);
        });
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
void ContactsWorkspace::findDuplicates()
{
    const auto book = mAddressBookView->currentIndex().data(Akonadi::EntityTreeModel::CollectionRole).value<Akonadi::Collection>();
    if (!book.isValid()) {
        showError(i18nc("@info", "Choose an address book to look for duplicates in."));
        return;
    }
    // Every contact of the address book, not only those the search lists.
    const QAbstractItemModel *items = mFilterModel->sourceModel();
    QList<Akonadi::Item> contactItems;
    QList<Akonadi::Item> groupItems;
    KContacts::Addressee::List contacts;
    for (int row = 0, rows = items->rowCount(); row < rows; ++row) {
        const auto item = items->index(row, 0).data(Akonadi::EntityTreeModel::ItemRole).value<Akonadi::Item>();
        if (item.hasPayload<KContacts::Addressee>()) {
            contactItems.append(item);
            contacts.append(item.payload<KContacts::Addressee>());
        } else if (item.hasPayload<KContacts::ContactGroup>()) {
            groupItems.append(item);
        }
    }
    const QList<ContactDuplicates::Group> groups = ContactDuplicates::find(contacts);
    if (groups.isEmpty()) {
        showInformation(i18nc("@info %1 is an address book", "No duplicate contacts were found in %1.", book.displayName()));
        return;
    }
    if (!(book.rights() & Akonadi::Collection::CanChangeItem) || !(book.rights() & Akonadi::Collection::CanDeleteItem)) {
        showError(i18ncp("@info %2 is an address book",
                         "%2 has 1 set of contacts that look the same, but it does not allow changing and deleting contacts, so they cannot be merged.",
                         "%2 has %1 sets of contacts that look the same, but it does not allow changing and deleting contacts, so they cannot be merged.",
                         groups.size(),
                         book.displayName()));
        return;
    }
    QPointer<DuplicatesDialog> dialog = new DuplicatesDialog(contacts, groups, this);
    const bool accepted = dialog->exec() == QDialog::Accepted && dialog;
    const QList<DuplicatesDialog::Merge> merges = accepted ? dialog->merges() : QList<DuplicatesDialog::Merge>();
    delete dialog;
    if (merges.isEmpty()) {
        return;
    }

    // A copy of every contact involved comes first, so a merge can be undone by importing it.
    KContacts::Addressee::List involved;
    int removedCount = 0;
    for (const DuplicatesDialog::Merge &merge : merges) {
        involved.append(contacts.at(merge.kept));
        for (const int other : merge.others) {
            involved.append(contacts.at(other));
            ++removedCount;
        }
    }
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + u"/contact-merges"_s;
    const QString path = folder + u"/merge-"_s + QDateTime::currentDateTime().toString(u"yyyyMMdd-HHmmss"_s) + u".vcf"_s;
    if (KMessageBox::warningContinueCancel(this,
                                           i18ncp("@info %2 is a file",
                                                  "Merge 1 contact into the one kept? It is deleted once its details are added. A copy of every "
                                                  "contact involved is saved first to “%2”; import it to get them back.",
                                                  "Merge %1 contacts into the ones kept? They are deleted once their details are added. A copy of "
                                                  "every contact involved is saved first to “%2”; import it to get them back.",
                                                  removedCount,
                                                  path),
                                           i18nc("@title:window", "Merge Contacts"),
                                           KGuiItem(i18nc("@action:button", "Merge"), u"merge"_s))
        != KMessageBox::Continue) {
        return;
    }
    QSaveFile backup(path);
    if (!QDir().mkpath(folder) || !backup.open(QIODevice::WriteOnly) || backup.write(VCardTransfer::write(involved)) < 0 || !backup.commit()) {
        showError(i18nc("@info %1 is a file name, %2 the error", "Nothing was merged: the copy “%1” could not be saved: %2", path, backup.errorString()));
        return;
    }

    // Saved on this computer at once, and sent to the account when it is online.
    struct Progress {
        int remaining = 0;
        int merged = 0;
        int failed = 0;
    };
    auto progress = std::make_shared<Progress>();
    progress->remaining = int(merges.size());
    const auto finish = [this, progress, path]() {
        if (--progress->remaining > 0) {
            return;
        }
        const QString done = i18ncp("@info %2 is a file",
                                    "Merged 1 contact. The contacts from before are in “%2”.",
                                    "Merged %1 contacts. The contacts from before are in “%2”.",
                                    progress->merged,
                                    path);
        if (progress->failed > 0) {
            showError(done + u' ' + i18ncp("@info", "1 set could not be merged.", "%1 sets could not be merged.", progress->failed));
        } else {
            showInformation(done);
        }
    };
    const auto referenceTo = [&contactItems, &contacts](int index) {
        return ContactDuplicates::Reference{QString::number(contactItems.at(index).id()), contacts.at(index).uid()};
    };
    // Groups that list a merged contact list the one kept instead, each saved once for every merge.
    for (Akonadi::Item group : std::as_const(groupItems)) {
        auto payload = group.payload<KContacts::ContactGroup>();
        bool changed = false;
        for (const DuplicatesDialog::Merge &merge : merges) {
            QList<ContactDuplicates::Reference> removed;
            for (const int other : merge.others) {
                removed.append(referenceTo(other));
            }
            changed = ContactDuplicates::redirect(payload, removed, referenceTo(merge.kept)) || changed;
        }
        if (changed) {
            group.setPayload<KContacts::ContactGroup>(payload);
            auto job = new Akonadi::ItemModifyJob(group, this);
            connect(job, &KJob::result, this, [this, job]() {
                if (job->error()) {
                    showError(i18nc("@info %1 is the error message", "A group could not be updated to list the contact kept: %1", job->errorString()));
                }
            });
        }
    }
    for (const DuplicatesDialog::Merge &merge : merges) {
        Akonadi::Item kept = contactItems.at(merge.kept);
        KContacts::Addressee::List others;
        Akonadi::Item::List removedItems;
        for (const int other : merge.others) {
            others.append(contacts.at(other));
            removedItems.append(contactItems.at(other));
        }
        kept.setPayload<KContacts::Addressee>(ContactDuplicates::merged(contacts.at(merge.kept), others));
        auto modify = new Akonadi::ItemModifyJob(kept, this);
        connect(modify, &KJob::result, this, [this, modify, removedItems, progress, finish]() {
            if (modify->error()) {
                ++progress->failed;
                finish();
                return;
            }
            auto remove = new Akonadi::ItemDeleteJob(removedItems, this);
            connect(remove, &KJob::result, this, [remove, removedItems, progress, finish]() {
                if (remove->error()) {
                    ++progress->failed;
                } else {
                    progress->merged += int(removedItems.size());
                }
                finish();
            });
        });
    }
}
} // namespace KMail

#include "moc_contactsworkspace.cpp"
