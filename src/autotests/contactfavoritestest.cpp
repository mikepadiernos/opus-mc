/*
    SPDX-FileCopyrightText: 2026 Mike Padiernos <mike@padiernos.me>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The favorite contacts behind Contacts' pinned Favorites (#569).

#include "../contacts/contactfavorites.h"

#include <Akonadi/Collection>
#include <Akonadi/EntityTreeModel>
#include <Akonadi/Item>

#include <QAbstractItemModelTester>
#include <QStandardItemModel>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
using KMail::ContactFavoritesModel;

namespace
{
QStandardItem *contact(const QString &name, qint64 id)
{
    Akonadi::Item item(id);
    item.setMimeType(u"text/directory"_s);
    auto row = new QStandardItem(name);
    row->setData(QVariant::fromValue(item), Akonadi::EntityTreeModel::ItemRole);
    return row;
}

QStringList names(const QAbstractItemModel &model)
{
    QStringList found;
    for (int row = 0; row < model.rowCount(); ++row) {
        found.append(model.index(row, 0).data().toString());
    }
    return found;
}
}

class ContactFavoritesTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void listsAndStarsFavorites()
    {
        QStandardItemModel source;
        source.appendRow(contact(u"Ada"_s, 11));
        source.appendRow(contact(u"Grace"_s, 12));
        source.appendRow(contact(u"Linus"_s, 13));
        // An address book row, as a flat list of every address book has them.
        auto book = new QStandardItem(u"Personal"_s);
        book->setData(QVariant::fromValue(Akonadi::Collection(4)), Akonadi::EntityTreeModel::CollectionRole);
        source.appendRow(book);

        ContactFavoritesModel model;
        model.setSourceModel(&source);
        QAbstractItemModelTester tester(&model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QCOMPARE(model.rowCount(), 4);
        QVERIFY(!model.onlyFavorites());

        model.setFavorites({12});
        QCOMPARE(model.favorites(), QSet<qint64>{12});
        QVERIFY(model.index(1, 0).data(Qt::DecorationRole).isValid());
        QVERIFY(!model.index(0, 0).data(Qt::DecorationRole).isValid());

        model.setOnlyFavorites(true);
        QCOMPARE(names(model), QStringList{u"Grace"_s});
        model.setFavorites({11, 13, 99});
        QCOMPARE(names(model), (QStringList{u"Ada"_s, u"Linus"_s}));
        model.setOnlyFavorites(false);
        QCOMPARE(model.rowCount(), 4);

        QCOMPARE(ContactFavoritesModel::count(&source, {11, 13, 99}, false), 3);
        QCOMPARE(ContactFavoritesModel::count(&source, {11, 13, 99}, true), 2);
        QCOMPARE(ContactFavoritesModel::count(nullptr, {}, false), 0);
    }
};

QTEST_MAIN(ContactFavoritesTest)
#include "contactfavoritestest.moc"
