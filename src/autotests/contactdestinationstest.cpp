/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "../contacts/contactdestinations.h"

#include <Akonadi/EntityTreeModel>

#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using namespace KMail::ContactDestinations;

namespace
{
const QString contactType = u"text/directory"_s;
const QString groupType = u"application/x-vnd.kde.contactgroup"_s;

QStandardItem *book(Akonadi::Collection::Id id, const QString &name, const QStringList &types, Akonadi::Collection::Rights rights)
{
    Akonadi::Collection collection(id);
    collection.setName(name);
    collection.setContentMimeTypes(types);
    collection.setRights(rights);
    auto item = new QStandardItem(name);
    item->setData(QVariant::fromValue(collection), Akonadi::EntityTreeModel::CollectionRole);
    return item;
}

QStringList labels(const QList<Destination> &destinations)
{
    QStringList result;
    for (const Destination &destination : destinations) {
        result.append(destination.label);
    }
    return result;
}
}

class ContactDestinationsTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void listsTheOtherWritableAddressBooks()
    {
        const auto all = Akonadi::Collection::AllRights;
        QStandardItemModel model;
        model.appendRow(book(1, u"Local Address Book"_s, {contactType, groupType}, all));
        auto account = book(2, u"Nextcloud"_s, {Akonadi::Collection::mimeType()}, Akonadi::Collection::ReadOnly);
        account->appendRow(book(3, u"Family"_s, {contactType, groupType}, all));
        account->appendRow(book(4, u"Shared with me"_s, {contactType}, Akonadi::Collection::ReadOnly));
        account->appendRow(book(5, u"People only"_s, {contactType}, Akonadi::Collection::CanCreateItem));
        model.appendRow(account);

        QCOMPARE(labels(forEntry(&model, 1, contactType)), (QStringList{u"Nextcloud › Family"_s, u"Nextcloud › People only"_s}));
        QCOMPARE(forEntry(&model, 1, contactType).constFirst().collection.id(), 3);
        // Groups only where groups are kept.
        QCOMPARE(labels(forEntry(&model, 3, groupType)), (QStringList{u"Local Address Book"_s}));
        QVERIFY(forEntry(&model, 1, QString()).isEmpty());
        QVERIFY(forEntry(nullptr, 1, contactType).isEmpty());
    }

    void movingNeedsTheRightToRemove()
    {
        Akonadi::Collection writable(1);
        writable.setRights(Akonadi::Collection::AllRights);
        QVERIFY(canMoveOutOf(writable));
        Akonadi::Collection addOnly(2);
        addOnly.setRights(Akonadi::Collection::CanCreateItem);
        QVERIFY(!canMoveOutOf(addOnly));
    }
};

QTEST_GUILESS_MAIN(ContactDestinationsTest)
#include "contactdestinationstest.moc"
