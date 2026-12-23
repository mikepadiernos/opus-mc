/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/folderroles.h"

#include <Akonadi/EntityTreeModel>
#include <Akonadi/SpecialCollectionAttribute>

#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::FolderRoles::Role;

namespace
{
QStandardItem *folder(const QString &name, qint64 id, const QString &resource, const QByteArray &type = {})
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    collection.setResource(resource);
    if (!type.isEmpty()) {
        collection.attribute<Akonadi::SpecialCollectionAttribute>(Akonadi::Collection::AddIfMissing)->setCollectionType(type);
    }
    auto item = new QStandardItem(name);
    item->setData(QVariant::fromValue(collection), Akonadi::EntityTreeModel::CollectionRole);
    return item;
}
} // namespace

class FolderRolesTest : public QObject
{
    Q_OBJECT
private:
    QStandardItemModel mModel;

private Q_SLOTS:
    void init()
    {
        mModel.clear();
        // An IMAP account: only its Inbox is marked; a folder called "Sent" is not a role by name.
        auto imap = folder(u"work@example.org"_s, 10, u"akonadi_imap_resource_0"_s);
        imap->appendRow(folder(u"INBOX"_s, 11, u"akonadi_imap_resource_0"_s, "inbox"));
        auto archive = folder(u"Archive"_s, 12, u"akonadi_imap_resource_0"_s);
        archive->appendRow(folder(u"2026"_s, 13, u"akonadi_imap_resource_0"_s));
        imap->appendRow(archive);
        imap->appendRow(folder(u"Sent"_s, 14, u"akonadi_imap_resource_0"_s));
        imap->appendRow(folder(u"Deleted Items"_s, 15, u"akonadi_imap_resource_0"_s));
        mModel.appendRow(imap);
        // Local Folders: every role is a marked special collection.
        auto local = folder(u"Local Folders"_s, 1, u"akonadi_maildir_resource_0"_s, "local-mail");
        local->appendRow(folder(u"inbox"_s, 2, u"akonadi_maildir_resource_0"_s, "inbox"));
        local->appendRow(folder(u"drafts"_s, 3, u"akonadi_maildir_resource_0"_s, "drafts"));
        local->appendRow(folder(u"sent-mail"_s, 4, u"akonadi_maildir_resource_0"_s, "sent-mail"));
        local->appendRow(folder(u"trash"_s, 5, u"akonadi_maildir_resource_0"_s, "trash"));
        local->appendRow(folder(u"spam"_s, 6, u"akonadi_maildir_resource_0"_s, "spam"));
        mModel.appendRow(local);
    }

    void accountRootIsTheTopLevelFolder()
    {
        const QModelIndex nested = mModel.index(0, 0, mModel.index(1, 0, mModel.index(0, 0)));
        QCOMPARE(nested.data().toString(), u"2026"_s);
        QCOMPARE(KMail::FolderRoles::accountRoot(nested), mModel.index(0, 0));
        QCOMPARE(KMail::FolderRoles::accountRoot(mModel.index(1, 0)), mModel.index(1, 0));
        QVERIFY(!KMail::FolderRoles::accountRoot(QModelIndex()).isValid());
    }

    void markedFoldersHaveTheirRoles()
    {
        const QModelIndex local = mModel.index(1, 0);
        QCOMPARE(KMail::FolderRoles::find(&mModel, local, Role::Inbox).id(), 2);
        QCOMPARE(KMail::FolderRoles::find(&mModel, local, Role::Drafts).id(), 3);
        QCOMPARE(KMail::FolderRoles::find(&mModel, local, Role::Sent).id(), 4);
        QCOMPARE(KMail::FolderRoles::find(&mModel, local, Role::Trash).id(), 5);
        QCOMPARE(KMail::FolderRoles::find(&mModel, local, Role::Junk).id(), 6);
        // Archive has no marker; it comes only from the archive settings.
        QVERIFY(!KMail::FolderRoles::find(&mModel, local, Role::Archive).isValid());
    }

    void configuredFoldersComeFirstAndNamesAloneDoNotCount()
    {
        const QModelIndex imap = mModel.index(0, 0);
        QCOMPARE(KMail::FolderRoles::find(&mModel, imap, Role::Inbox).id(), 11);
        // "Sent" and "Archive" are only names; without settings the account has neither role.
        QVERIFY(!KMail::FolderRoles::find(&mModel, imap, Role::Sent).isValid());
        QVERIFY(!KMail::FolderRoles::find(&mModel, imap, Role::Archive).isValid());
        // Roles from the identity, the resource, and the archive settings.
        const QHash<Role, Akonadi::Collection::Id> configured{{Role::Sent, 14}, {Role::Trash, 15}, {Role::Archive, 12}, {Role::Drafts, 3}};
        QCOMPARE(KMail::FolderRoles::find(&mModel, imap, Role::Sent, configured).id(), 14);
        QCOMPARE(KMail::FolderRoles::find(&mModel, imap, Role::Trash, configured).id(), 15);
        QCOMPARE(KMail::FolderRoles::find(&mModel, imap, Role::Archive, configured).id(), 12);
        // A configured folder may be in another account, such as drafts kept locally.
        QCOMPARE(KMail::FolderRoles::find(&mModel, imap, Role::Drafts, configured).id(), 3);
        // A configured folder that is gone falls back to the marked one.
        QCOMPARE(KMail::FolderRoles::find(&mModel, imap, Role::Inbox, {{Role::Inbox, 999}}).id(), 11);
        // This account's Junk is not the local one.
        QVERIFY(!KMail::FolderRoles::find(&mModel, imap, Role::Junk).isValid());
    }

    void everyRoleHasANameAndASymbolicIcon()
    {
        const auto roles = KMail::FolderRoles::allRoles();
        QCOMPARE(roles.size(), 6);
        for (const Role role : roles) {
            QVERIFY(!KMail::FolderRoles::name(role).isEmpty());
            QVERIFY(KMail::FolderRoles::iconName(role).endsWith(u"-symbolic"_s));
        }
    }
};

QTEST_GUILESS_MAIN(FolderRolesTest)

#include "folderrolestest.moc"
