/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../widgets/expirefolderaction.h"

#include <KLocalizedString>

#include <QTest>

using namespace Qt::Literals::StringLiterals;

namespace
{
Akonadi::Collection mailFolder(Akonadi::Collection::Rights rights = Akonadi::Collection::AllRights)
{
    Akonadi::Collection folder(42);
    folder.setName(u"Inbox"_s);
    folder.setResource(u"akonadi_imap_resource_0"_s);
    folder.setContentMimeTypes({u"message/rfc822"_s, u"inode/directory"_s});
    folder.setRights(rights);
    return folder;
}
} // namespace

class ExpireFolderActionTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void textSaysWhatItDoes()
    {
        const QString text = KLocalizedString::removeAcceleratorMarker(KMail::ExpireFolderAction::text());
        QCOMPARE(text, u"Expire Old Messages Now"_s);
        QVERIFY(!text.contains(u"Settings"_s));
    }

    void enabledForMailFolderWithMessages()
    {
        QVERIFY(KMail::ExpireFolderAction::canExpire(mailFolder(), 3));
    }

    void disabledForEmptyFolder()
    {
        QVERIFY(!KMail::ExpireFolderAction::canExpire(mailFolder(), 0));
        // Statistics that were not fetched report -1.
        QVERIFY(!KMail::ExpireFolderAction::canExpire(mailFolder(), -1));
    }

    void disabledForInvalidFolder()
    {
        QVERIFY(!KMail::ExpireFolderAction::canExpire(Akonadi::Collection(), 3));
    }

    void disabledWithoutDeleteRight()
    {
        Akonadi::Collection::Rights rights(Akonadi::Collection::AllRights);
        rights.setFlag(Akonadi::Collection::CanDeleteItem, false);
        QVERIFY(!KMail::ExpireFolderAction::canExpire(mailFolder(Akonadi::Collection::ReadOnly), 3));
        QVERIFY(!KMail::ExpireFolderAction::canExpire(mailFolder(rights), 3));
    }

    void disabledForStructuralFolder()
    {
        auto folder = mailFolder();
        folder.setContentMimeTypes({u"inode/directory"_s});
        QVERIFY(!KMail::ExpireFolderAction::canExpire(folder, 3));
        folder.setContentMimeTypes({});
        QVERIFY(!KMail::ExpireFolderAction::canExpire(folder, 3));
    }

    void disabledForVirtualFolder()
    {
        auto folder = mailFolder();
        folder.setVirtual(true);
        QVERIFY(!KMail::ExpireFolderAction::canExpire(folder, 3));

        auto search = mailFolder();
        search.setResource(u"akonadi_search_resource"_s);
        QVERIFY(!KMail::ExpireFolderAction::canExpire(search, 3));
    }
};

QTEST_GUILESS_MAIN(ExpireFolderActionTest)

#include "expirefolderactiontest.moc"
